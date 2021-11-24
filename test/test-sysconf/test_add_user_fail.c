#include "test_sysconf.h"

void test_add_user_nonexistent_shell(UNUSED void** state) {
    userdata_t incorrect_user;
    snapshot_t snapshot;

    assert_int_equal(sysconf_add_group(get_testgroup_one()), 0);

    snapshot_init(&snapshot);

    incorrect_user = *get_testuser_one();

    incorrect_user.shell_path = "/this/path/does/not/exist";

    assert_int_not_equal(sysconf_add_user(&incorrect_user), 0);

    assert_false(snapshot_state_changed(&snapshot));
    snapshot_clean(&snapshot);
}

void test_add_user_nonexistent_group(UNUSED void** state) {
    userdata_t incorrect_user;
    snapshot_t snapshot;

    snapshot_init(&snapshot);

    incorrect_user = *get_testuser_one();

    assert_int_not_equal(sysconf_add_user(&incorrect_user), 0);

    assert_false(snapshot_state_changed(&snapshot));
    snapshot_clean(&snapshot);
}

void test_add_user_primary_group_not_in_grouplist(UNUSED void** state) {
    userdata_t incorrect_user;
    snapshot_t snapshot;

    assert_int_equal(sysconf_add_group(get_testgroup_one()), 0);
    assert_int_equal(sysconf_add_group(get_testgroup_two()), 0);

    snapshot_init(&snapshot);

    incorrect_user = *get_testuser_one();
    incorrect_user.primary_group_id = TESTGROUP_TWO_GID;

    assert_int_not_equal(sysconf_add_user(&incorrect_user), 0);

    assert_false(snapshot_state_changed(&snapshot));
    snapshot_clean(&snapshot);
}

void test_add_user_duplicate_id_and_name(UNUSED void** state) {
    userdata_t incorrect_user;
    snapshot_t snapshot;

    assert_int_equal(sysconf_add_group(get_testgroup_one()), 0);
    assert_int_equal(sysconf_add_group(get_testgroup_two()), 0);
    assert_int_equal(sysconf_add_user(get_testuser_one()), 0);
    assert_int_equal(sysconf_add_user(get_testuser_two()), 0);

    snapshot_init(&snapshot);

    incorrect_user = *get_testuser_one();
    incorrect_user.user_id = TESTUSER_TWO_ID;

    assert_int_not_equal(sysconf_add_user(&incorrect_user), 0);

    assert_false(snapshot_state_changed(&snapshot));
    snapshot_clean(&snapshot);
}