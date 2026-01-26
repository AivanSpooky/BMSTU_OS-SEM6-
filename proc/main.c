#include "proc_info.h"
#include <unistd.h>

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        fprintf(stderr, "Usage: %s <pid>\n", argv[0]);
        return 1;
    }

    char *pid = argv[1];
    FILE *common = fopen("common.txt", "w");
    if (!common)
    {
        perror("fopen() error");
        exit(1);
    }
    FILE *environ = fopen("environ.txt", "w");
    if (!environ)
    {
        perror("fopen() error");
        exit(1);
    }
    FILE *maps = fopen("maps.txt", "w");
    if (!maps)
    {
        perror("fopen() error");
        exit(1);
    }
    FILE *pagemap = fopen("pagemap.txt", "w");
    if (!pagemap)
    {
        perror("fopen() error");
        exit(1);
    }
    FILE *stat = fopen("stat.txt", "w");
    if (!stat)
    {
        perror("fopen() error");
        exit(1);
    }

    get_cmdline_info(pid, common);
    get_cwd_info(pid, common);
    get_environ_info(pid, environ);
    get_exe_info(pid, common);
    get_fd_info(pid, common);
    get_maps_info(pid, maps);
    get_mem_info(pid, maps);
    get_root_info(pid, common);
    get_stat_info(pid, stat);
    get_task_info(pid, common);
    int present = get_pagemap_info(pid, pagemap);
    printf("present = %d\n", present);

    fclose(common);
    fclose(environ);
    fclose(maps);
    fclose(pagemap);
    fclose(stat);

    return 0;
}