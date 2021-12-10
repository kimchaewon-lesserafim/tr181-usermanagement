#include "common_test_data.h"

static groupdata_t testgroup_one = {
    .group_id = TESTGROUP_ONE_GID,
    .groupname = TESTGROUP_ONE_NAME,
};

static groupdata_t testgroup_two = {
    .group_id = TESTGROUP_TWO_GID,
    .groupname = TESTGROUP_TWO_NAME
};

static userdata_t testuser_one = {
    .user_id = TESTUSER_ONE_ID,
    .username = TESTUSER_ONE_NAME,
    .password = TESTUSER_ONE_PASSWORD,
    .home_dir = TESTUSER_ONE_HOMEDIR,
    .shell_path = TESTUSER_ONE_SHELL,
    .primary_group_id = TESTUSER_ONE_PRIM_GID,
    .all_group_ids.size = 1,
    .all_group_ids.list = TESTUSER_ONE_GROUPS_PTR,
};

static userdata_t testuser_two = {
    .user_id = TESTUSER_TWO_ID,
    .username = TESTUSER_TWO_NAME,
    .password = TESTUSER_TWO_PASSWORD,
    .home_dir = TESTUSER_TWO_HOMEDIR,
    .shell_path = TESTUSER_TWO_SHELL,
    .primary_group_id = TESTUSER_TWO_PRIM_GID,
    .all_group_ids.size = TESTUSER_TWO_GROUPS_SIZE,
    .all_group_ids.list = TESTUSER_TWO_GROUPS_PTR
};

groupdata_t* get_testgroup_one() {
    return &testgroup_one;
}

groupdata_t* get_testgroup_two() {
    return &testgroup_two;
}

userdata_t* get_testuser_one() {
    return &testuser_one;
}

userdata_t* get_testuser_two() {
    return &testuser_two;
}
