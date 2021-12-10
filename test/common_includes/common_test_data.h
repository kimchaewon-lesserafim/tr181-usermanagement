#ifndef __COMMON_TEST_DATA_H__
#define __COMMON_TEST_DATA_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "usermanagement_sysconf.h"

#define PASSWD_FILENAME "/etc/passwd"
#define SHADOW_FILENAME "/etc/shadow"
#define GROUP_FILENAME "/etc/group"

#define PASSWD_BACKUP_FILENAME "/etc/passwd.testbackup.kasgfab"
#define SHADOW_BACKUP_FILENAME "/etc/shadow.testbackup.aewtrhj"
#define GROUP_BACKUP_FILENAME "/etc/group.testbackup.bsifvbg"

#define BUFFER_SIZE 512
#define SECONDS_PER_DAY (60 * 60 * 24)

#define TESTGROUP_ONE_GID 555
#define TESTGROUP_ONE_NAME "testgroup_one"
#define TESTGROUP_ONE_GRP_ENTRY "testgroup_one:x:555:"

#define TESTGROUP_TWO_GID 666
#define TESTGROUP_TWO_NAME "testgroup_two"
#define TESTGROUP_TWO_GRP_ENTRY "testgroup_two:x:666:"

UNUSED static gid_t testuser_one_gid_list[1] = {
    TESTGROUP_ONE_GID
};

UNUSED static gid_t testuser_two_gid_list[2] = {
    TESTGROUP_ONE_GID,
    TESTGROUP_TWO_GID
};

#define TESTUSER_ONE_ID 999
#define TESTUSER_ONE_NAME "testuser_one"
#define TESTUSER_ONE_PASSWORD "password"
#define TESTUSER_ONE_PRIM_GID TESTGROUP_ONE_GID
#define TESTUSER_ONE_GROUPS_SIZE 1
#define TESTUSER_ONE_GROUPS_PTR (&testuser_one_gid_list[0])
#define TESTUSER_ONE_HOMEDIR "/"
#define TESTUSER_ONE_SHELL "/bin/bash"
#define TESTUSER_ONE_PASSWD_ENTRY "testuser_one:x:999:555:testuser_one:/:/bin/bash"

#define TESTUSER_TWO_ID 888
#define TESTUSER_TWO_NAME "testuser_two"
#define TESTUSER_TWO_PASSWORD "qwerty"
#define TESTUSER_TWO_PRIM_GID TESTGROUP_TWO_GID
#define TESTUSER_TWO_GROUPS_SIZE 2
#define TESTUSER_TWO_GROUPS_PTR (&testuser_two_gid_list[0])
#define TESTUSER_TWO_HOMEDIR "/"
#define TESTUSER_TWO_SHELL "/bin/true"
#define TESTUSER_TWO_PASSWD_ENTRY "testuser_two:x:888:666:testuser_two:/:/bin/true"

groupdata_t* get_testgroup_one();
groupdata_t* get_testgroup_two();

userdata_t* get_testuser_one();
userdata_t* get_testuser_two();

#ifdef __cplusplus
}
#endif

#endif // __COMMON_TEST_DATA_H__