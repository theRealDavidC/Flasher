#ifndef CLI_H
#define CLI_H

typedef enum {
    CMD_HELP,
    CMD_VERSION,
    CMD_LIST,
    CMD_WRITE,
    CMD_UNKNOWN,
} Command;

typedef struct {
    Command     cmd;
    const char *iso_path;
    const char *dev_path;
    int         force;
} CliArgs;

int cli_parse(int argc, char **argv, CliArgs *out);
int cmd_list(void);
int cmd_write(const CliArgs *args);
int cmd_help(void);
int cmd_version(void);

#endif
