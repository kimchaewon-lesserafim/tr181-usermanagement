#include "mock_sysconf.h"

#include <stdarg.h>
#include <setjmp.h>
#include <stdlib.h>
#include <cmocka.h>

static void assert_string_equal_null(const char* str1, const char* str2) {
    if((str1 == NULL) && (str2 == NULL)) {
        return;
    }
    if((str1 == NULL) || (str2 == NULL)) {
        fail();
        return;
    }
    assert_string_equal(str1, str2);
}

static void assert_userdata_equals(const userdata_t* p_expected, const userdata_t* p_actual) {
    if((p_expected == NULL) && (p_actual == NULL)) {
        return;
    }
    if((p_expected == NULL) || (p_actual == NULL)) {
        fail();
    }
    assert_string_equal_null(p_expected->username, p_actual->username);
    assert_int_equal(p_expected->user_id, p_actual->user_id);
    assert_string_equal_null(p_expected->password, p_actual->password);
    assert_string_equal_null(p_expected->home_dir, p_actual->home_dir);
    assert_string_equal_null(p_expected->shell_path, p_actual->shell_path);
    assert_int_equal(p_expected->primary_group_id, p_actual->primary_group_id);
    assert_int_equal(p_expected->all_group_ids.size, p_actual->all_group_ids.size);
    size_t size_of_gid_list = p_expected->all_group_ids.size;
    assert_memory_equal(p_expected->all_group_ids.list, p_actual->all_group_ids.list, size_of_gid_list * sizeof(gid_t));
}

static void assert_groupdata_equals(const groupdata_t* p_expected, const groupdata_t* p_actual) {
    if((p_expected == NULL) && (p_actual == NULL)) {
        return;
    }
    if((p_expected == NULL) || (p_actual == NULL)) {
        fail();
    }
    assert_int_equal(p_expected->group_id, p_actual->group_id);
    assert_string_equal_null(p_expected->groupname, p_actual->groupname);
}


bool __wrap_sysconf_check_userdata_new(const userdata_t* const user_to_check) {
    userdata_t* expected_userdata = (userdata_t*) mock();
    bool retval = (bool) mock();

    assert_userdata_equals(expected_userdata, user_to_check);

    return retval;
}

bool __wrap_sysconf_check_userdata_edit(const userdata_t* const user_to_check) {
    userdata_t* expected_userdata = (userdata_t*) mock();
    bool retval = (bool) mock();

    assert_userdata_equals(expected_userdata, user_to_check);

    return retval;
}


bool __wrap_sysconf_check_userdata_del(const userdata_t* const user_to_check) {
    userdata_t* expected_userdata = (userdata_t*) mock();
    bool retval = (bool) mock();

    assert_userdata_equals(expected_userdata, user_to_check);

    return retval;
}


bool __wrap_sysconf_check_groupdata_new(const groupdata_t* const group_to_check) {
    groupdata_t* expected_userdata = (groupdata_t*) mock();
    bool retval = (bool) mock();

    assert_groupdata_equals(expected_userdata, group_to_check);

    return retval;
}

bool __wrap_sysconf_check_groupdata_del(const groupdata_t* const group_to_check) {
    groupdata_t* expected_userdata = (groupdata_t*) mock();
    bool retval = (bool) mock();

    assert_groupdata_equals(expected_userdata, group_to_check);

    return retval;
}


int32_t __wrap_sysconf_add_user(const userdata_t* const user_to_add) {
    userdata_t* expected_userdata = (userdata_t*) mock();
    int32_t retval = (int32_t) mock();

    assert_userdata_equals(expected_userdata, user_to_add);

    return retval;
}

int32_t __wrap_sysconf_edit_user(const userdata_t* const user_to_edit) {
    userdata_t* expected_userdata = (userdata_t*) mock();
    int32_t retval = (int32_t) mock();

    assert_userdata_equals(expected_userdata, user_to_edit);

    return retval;
}

int32_t __wrap_sysconf_del_user(const userdata_t* const user_to_delete) {
    userdata_t* expected_userdata = (userdata_t*) mock();
    int32_t retval = (int32_t) mock();

    assert_userdata_equals(expected_userdata, user_to_delete);

    return retval;
}


int32_t __wrap_sysconf_add_group(const groupdata_t* const group_to_add) {
    groupdata_t* expected_userdata = (groupdata_t*) mock();
    int32_t retval = (int32_t) mock();

    assert_groupdata_equals(expected_userdata, group_to_add);

    return retval;
}

int32_t __wrap_sysconf_del_group(const groupdata_t* const group_to_delete) {
    groupdata_t* expected_userdata = (groupdata_t*) mock();
    int32_t retval = (int32_t) mock();

    assert_groupdata_equals(expected_userdata, group_to_delete);

    return retval;
}
