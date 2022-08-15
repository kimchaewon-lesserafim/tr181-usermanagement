#ifndef __TEST_SYSCONF_H__
#define __TEST_SYSCONF_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "usermanagement.h"

#include <stdarg.h>
#include <setjmp.h>
#include <stdlib.h>
#include <cmocka.h>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "common_test_data.h"
#include "filebuffer.h"
#include "snapshot.h"
#include "util.h"

void test_add_group(UNUSED void** state);

void test_add_user_passwd(UNUSED void** state);

void test_add_user_shadow(UNUSED void** state);

void test_add_user_invalid_passwd_shadow(UNUSED void** state);

void test_add_user_group(UNUSED void** state);

void test_change_user_homedir(UNUSED void** state);

void test_change_user_shell(UNUSED void** state);

void test_change_user_groups(UNUSED void** state);

void test_change_user_password(UNUSED void** state);

void test_change_user_empty_password(UNUSED void** state);

void test_add_user_nonexistent_shell(UNUSED void** state);

void test_add_user_nonexistent_group(UNUSED void** state);

void test_add_user_primary_group_not_in_grouplist(UNUSED void** state);

void test_add_user_duplicate_id_and_name(UNUSED void** state);

void test_change_user_nonexistent_shell(UNUSED void** state);

void test_change_user_nonexistent_groups(UNUSED void** state);

void test_add_incorrect_group(UNUSED void** sate);

#ifdef __cplusplus
}
#endif

#endif // __TEST_SYSCONF_H__
