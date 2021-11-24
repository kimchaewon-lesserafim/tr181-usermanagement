#include "util.h"
#include "common_test_data.h"

#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <stdio.h>

void copy_file(const char* source, const char* dest) {
    int fd_source = open(source, O_RDONLY);
    struct stat source_stats;
    fstat(fd_source, &source_stats);
    int fd_dest = open(dest, O_WRONLY | O_TRUNC | O_CREAT, source_stats.st_mode);
    lseek(fd_source, 0, SEEK_SET);
    lseek(fd_dest, 0, SEEK_SET);

    copy_file_range(fd_source, NULL, fd_dest, NULL, source_stats.st_size, 0);
    sync();

    close(fd_source);
    close(fd_dest);
}

int backup_system_files(UNUSED void** state) {
    remove(GROUP_BACKUP_FILENAME);
    remove(PASSWD_BACKUP_FILENAME);
    remove(SHADOW_BACKUP_FILENAME);
    copy_file(PASSWD_FILENAME, PASSWD_BACKUP_FILENAME);
    copy_file(SHADOW_FILENAME, SHADOW_BACKUP_FILENAME);
    copy_file(GROUP_FILENAME, GROUP_BACKUP_FILENAME);
    sync();
    return 0;
}

int restore_system_files(UNUSED void** state) {
    remove(GROUP_FILENAME);
    remove(PASSWD_FILENAME);
    remove(SHADOW_FILENAME);
    copy_file(PASSWD_BACKUP_FILENAME, PASSWD_FILENAME);
    copy_file(SHADOW_BACKUP_FILENAME, SHADOW_FILENAME);
    copy_file(GROUP_BACKUP_FILENAME, GROUP_FILENAME);
    sync();
    return 0;
}

int test_setup_noop(UNUSED void** state) {
    return 0;
}

int test_teardown_noop(UNUSED void** state) {
    return 0;
}