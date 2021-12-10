#include "test_sysconf.h"

static void setup_single_user_test_env() {
    assert_int_equal(sysconf_add_group(get_testgroup_one()), 0);
    assert_int_equal(sysconf_add_user(get_testuser_one()), 0);
}

void test_change_user_nonexistent_shell(UNUSED void** state) {
    snapshot_t orig_snapshot;
    userdata_t edit_data;

    setup_single_user_test_env();

    snapshot_init(&orig_snapshot);

    edit_data.user_id = TESTUSER_ONE_ID;
    edit_data.username = TESTUSER_ONE_NAME;
    edit_data.password = NULL;
    edit_data.primary_group_id = 0;
    edit_data.all_group_ids.size = 0;
    edit_data.all_group_ids.list = NULL;
    edit_data.home_dir = NULL;
    edit_data.shell_path = "/this/path/does/not/exist";

    assert_int_not_equal(sysconf_edit_user(&edit_data), 0);

    assert_false(snapshot_state_changed(&orig_snapshot));

    snapshot_clean(&orig_snapshot);
}

void test_change_user_nonexistent_groups(UNUSED void** state) {
    snapshot_t orig_snapshot;
    userdata_t edit_data;

    setup_single_user_test_env();

    snapshot_init(&orig_snapshot);

    gid_t new_group_id = TESTGROUP_TWO_GID;
    edit_data.user_id = TESTUSER_ONE_ID;
    edit_data.username = TESTUSER_ONE_NAME;
    edit_data.password = NULL;
    edit_data.primary_group_id = new_group_id;
    edit_data.all_group_ids.size = 1;
    edit_data.all_group_ids.list = &new_group_id;
    edit_data.home_dir = NULL;
    edit_data.shell_path = NULL;

    assert_int_not_equal(sysconf_edit_user(&edit_data), 0);

    assert_false(snapshot_state_changed(&orig_snapshot));

    snapshot_clean(&orig_snapshot);
}