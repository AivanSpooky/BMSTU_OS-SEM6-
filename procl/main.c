#include "proc_info.h"
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        fprintf(stderr, "Usage: %s <pid>\n", argv[0]);
        return 1;
    }

    int pid_num = atoi(argv[1]);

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
    FILE *stat_maps = fopen("stat_maps.txt", "w"); // Объединённый файл для stat и maps
    if (!stat_maps)
    {
        perror("fopen() error");
        exit(1);
    }
    FILE *mem = fopen("mem.txt", "w");
    if (!mem)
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

    get_cmdline_info(pid, common);
    get_cwd_info(pid, common);
    get_environ_info(pid, environ);
    get_exe_info(pid, common);
    get_fd_info(pid, common);

    // Запись информации о stat и maps в один файл
    fprintf(stat_maps, "===== STAT INFO =====\n");
    get_stat_info(pid, stat_maps);
    fprintf(stat_maps, "\n===== MAPS INFO =====\n");
    get_maps_info(pid, stat_maps);
    fclose(stat_maps);

    get_root_info(pid, common);
    int present = get_pagemap_info(pid, pagemap);
    get_task_info(pid, common);
    get_mem_info(pid_num, mem);
    fclose(mem);

    fclose(common);
    fclose(environ);
    fclose(pagemap);

    return 0;
}
