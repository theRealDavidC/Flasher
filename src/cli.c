#include "cli.h"
#include "device.h"
#include "flash.h"
#include "progress.h"

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>

#define VERSION "1.0.0"
#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define CYAN    "\033[36m"
#define DIM     "\033[2m"

typedef struct {
    uint64_t total;
    double   t_start;
} ProgressCtx;

static double now_sec(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

static void on_progress(uint64_t written, uint64_t total, double speed_mbs, void *userdata)
{
    (void)userdata;
    progress_render(written, total, speed_mbs);
}

int cli_parse(int argc, char **argv, CliArgs *out)
{
    memset(out, 0, sizeof(*out));
    out->cmd = CMD_UNKNOWN;

    if (argc < 2) {
        out->cmd = CMD_HELP;
        return 0;
    }

    const char *sub = argv[1];

    if (strcmp(sub, "help") == 0 || strcmp(sub, "--help") == 0 || strcmp(sub, "-h") == 0) {
        out->cmd = CMD_HELP;
        return 0;
    }

    if (strcmp(sub, "version") == 0 || strcmp(sub, "--version") == 0 || strcmp(sub, "-v") == 0) {
        out->cmd = CMD_VERSION;
        return 0;
    }

    if (strcmp(sub, "list") == 0) {
        out->cmd = CMD_LIST;
        return 0;
    }

    if (strcmp(sub, "write") == 0) {
        out->cmd = CMD_WRITE;

        int i = 2;
        while (i < argc) {
            if (strcmp(argv[i], "--force") == 0 || strcmp(argv[i], "-f") == 0) {
                out->force = 1;
            } else if (!out->iso_path) {
                out->iso_path = argv[i];
            } else if (!out->dev_path) {
                out->dev_path = argv[i];
            }
            i++;
        }

        if (!out->iso_path || !out->dev_path) {
            fprintf(stderr, RED "error:" RESET " usage: flasher write <image.iso> <device>\n");
            return -1;
        }

        return 0;
    }

    fprintf(stderr, RED "error:" RESET " unknown command '%s'. Run 'flasher help'.\n", sub);
    return -1;
}

int cmd_version(void)
{
    printf("flasher %s\n", VERSION);
    return 0;
}

int cmd_help(void)
{
    printf(BOLD "flasher" RESET " %s — bootable device writer\n\n", VERSION);
    printf(BOLD "USAGE\n" RESET);
    printf("  flasher <command> [options]\n\n");
    printf(BOLD "COMMANDS\n" RESET);
    printf("  %-28s %s\n", "list",                        "List available block devices");
    printf("  %-28s %s\n", "write <image> <device>",      "Write image to device");
    printf("  %-28s %s\n", "  --force, -f",               "Skip confirmation prompt");
    printf("  %-28s %s\n", "version",                     "Print version");
    printf("  %-28s %s\n", "help",                        "Show this message");
    printf("\n" BOLD "EXAMPLES\n" RESET);
    printf("  flasher list\n");
    printf("  flasher write ubuntu.iso /dev/sdb\n");
    printf("  flasher write --force arch.iso /dev/sdc\n");
    printf("\n" DIM "Note: write requires root privileges.\n" RESET);
    return 0;
}

int cmd_list(void)
{
    DeviceList list;

    if (device_list(&list) < 0) {
        fprintf(stderr, RED "error:" RESET " failed to read block devices\n");
        return 1;
    }

    if (list.count == 0) {
        printf("No block devices found.\n");
        return 0;
    }

    printf("\n");
    printf("  %-10s  %-10s  %-24s  %-8s  %s\n", "DEVICE", "SIZE", "MODEL", "REMOVABLE", "MOUNTED");
    printf("  %-10s  %-10s  %-24s  %-8s  %s\n",
           "----------", "----------", "------------------------", "--------", "-------");

    for (int i = 0; i < list.count; i++) {
        Device *d = &list.items[i];

        char size_buf[16];
        device_format_size(d->size_bytes, size_buf, sizeof(size_buf));

        const char *color = d->removable ? CYAN : RESET;

        printf("  %s%-10s%s  %-10s  %-24s  %-8s  %s\n",
               color, d->path, RESET,
               size_buf,
               d->model,
               d->removable ? GREEN "yes" RESET : DIM "no" RESET,
               d->mounted   ? YELLOW "yes" RESET : DIM "no" RESET);
    }

    printf("\n");
    return 0;
}

int cmd_write(const CliArgs *args)
{
    if (!device_is_valid(args->dev_path)) {
        fprintf(stderr, RED "error:" RESET " '%s' is not a valid block device\n", args->dev_path);
        return 1;
    }

    if (device_is_mounted(args->dev_path)) {
        fprintf(stderr, RED "error:" RESET " '%s' is currently mounted — unmount it first\n", args->dev_path);
        return 1;
    }

    if (!args->force) {
        printf(YELLOW "warning:" RESET " This will " BOLD "permanently overwrite" RESET " %s\n", args->dev_path);
        printf("  Source : %s\n", args->iso_path);
        printf("  Target : %s\n\n", args->dev_path);
        printf("Type 'yes' to continue: ");
        fflush(stdout);

        char answer[8] = {0};
        if (!fgets(answer, sizeof(answer), stdin) || strncmp(answer, "yes", 3) != 0) {
            printf("Aborted.\n");
            return 0;
        }
    }

    printf("\n  Writing " BOLD "%s" RESET " → " BOLD "%s" RESET "\n\n", args->iso_path, args->dev_path);

    double t_start = now_sec();

    FlashConfig cfg = {
        .src_path    = args->iso_path,
        .dst_path    = args->dev_path,
        .on_progress = on_progress,
        .userdata    = NULL,
    };

    FlashResult result = flash_write(&cfg);

    if (result != FLASH_OK) {
        printf("\n");
        fprintf(stderr, RED "error:" RESET " %s\n", flash_result_str(result));
        return 1;
    }

    struct stat st;
    uint64_t total = 0;
    if (stat(args->iso_path, &st) == 0)
        total = (uint64_t)st.st_size;

    progress_done(total, now_sec() - t_start);
    printf("\n  " GREEN "✓" RESET "  Device is ready.\n\n");
    return 0;
}
