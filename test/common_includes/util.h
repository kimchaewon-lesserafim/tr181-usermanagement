#ifndef __UTIL_H__
#define __UTIL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <amxc/amxc_macros.h>

void copy_file(const char* source, const char* dest);

int backup_system_files(UNUSED void** state);

int restore_system_files(UNUSED void** state);

int test_setup_noop(UNUSED void** state);

int test_teardown_noop(UNUSED void** state);

#ifdef __cplusplus
}
#endif

#endif // __UTIL_H__
