#include "cli.h"

#include <stdio.h>

int main(int argc, char **argv)
{
    CliArgs args;

    if (cli_parse(argc, argv, &args) < 0)
        return 1;

    switch (args.cmd) {
    case CMD_HELP:    return cmd_help();
    case CMD_VERSION: return cmd_version();
    case CMD_LIST:    return cmd_list();
    case CMD_WRITE:   return cmd_write(&args);
    default:          return 1;
    }
}
