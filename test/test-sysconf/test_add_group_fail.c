#include "test_sysconf.h"

void test_add_incorrect_group(UNUSED void** sate) {
    groupdata_t incorrect_group;
    snapshot_t snapshot;

    assert_int_equal(sysconf_add_group(get_testgroup_one()), 0);
    assert_int_equal(sysconf_add_group(get_testgroup_two()), 0);

    snapshot_init(&snapshot);

    incorrect_group = *get_testgroup_one();
    incorrect_group.group_id = TESTGROUP_TWO_GID;

    assert_int_not_equal(sysconf_add_group(&incorrect_group), 0);

    assert_false(snapshot_state_changed(&snapshot));
    snapshot_clean(&snapshot);
}