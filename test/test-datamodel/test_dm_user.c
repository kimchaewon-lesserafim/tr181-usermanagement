#include "test_datamodel.h"
#include "test_environment.h"
#include "dm_usermanagement.h"

#define TESTUSER_GROUPID DEFAULT_GROUP_ID

#define NEW_SHELL_ALIAS "new-shell"
#define NEW_SHELL_PATH "Users.SupportedShell."NEW_SHELL_ALIAS "."
#define NEW_SHELL_NAME "/bin/true"

static gid_t testuser_gid = TESTUSER_GROUPID;

static const userdata_t empty_user = {
    .username = NULL,
    .user_id = 0,
    .password = NULL,
    .home_dir = NULL,
    .shell_path = NULL,
    .primary_group_id = 0,
    .all_group_ids.size = 0,
    .all_group_ids.list = NULL,
};

static const userdata_t test_user = {
    .username = "test-user",
    .user_id = 666,
    .password = "password",
    .home_dir = "/",
    .shell_path = "/bin/bash",
    .primary_group_id = TESTUSER_GROUPID,
    .all_group_ids.size = 1,
    .all_group_ids.list = &testuser_gid,
};

static const user_dm_object_t test_user_dm_object = {
    .m_alias = "testusr",
    .m_index = 8,
    .m_user_id = 666,
    .m_username = "test-user",
    .m_password = "password",
    .m_group_participation = DEFAULT_GROUP_PATH,
    .m_role_participation = "",
    .m_shell = DEFAULT_SHELL_PATH,
    .m_homedir = "/",
    .m_enable = true,
    .m_static_user = false,
    .m_remote_access_capable = true,
    .m_language = "",
};

void test_add_user(UNUSED void** state) {
    amxd_object_t* p_user_dm_obj = NULL;

    setup_default_dm(get_test_datamodel());

    add_user_to_dm(get_test_datamodel(), &test_user_dm_object, &p_user_dm_obj);
    amxc_var_t* p_event_variant = convert_user_to_amxc_var(&test_user_dm_object);

    will_return(__wrap_sysconf_add_user, &test_user);
    will_return(__wrap_sysconf_add_user, 0);

    _sync_user_to_system("dm:instance-added", p_event_variant, NULL);

    userdata_t expected_del_user = empty_user;
    expected_del_user.username = test_user.username;
    expected_del_user.user_id = test_user.user_id;

    will_return(__wrap_sysconf_del_user, &expected_del_user);
    will_return(__wrap_sysconf_del_user, 0);

    amxd_object_delete(&p_user_dm_obj);

    _del_user_from_system("dm:instance-removed", p_event_variant, NULL);

    amxc_var_delete(&p_event_variant);

    teardown_default_dm();
}

void test_edit_user_homedir(UNUSED void** state) {
    userdata_t edited_user;
    user_dm_object_t edited_user_dm_object = test_user_dm_object;
    amxd_object_t* p_user_dm_obj = NULL;

    setup_default_dm(get_test_datamodel());

    edited_user.user_id = test_user.user_id;
    edited_user.username = test_user.username;
    edited_user.home_dir = "/root";
    edited_user.shell_path = NULL;
    edited_user.password = NULL;
    edited_user.primary_group_id = 0;
    edited_user.all_group_ids.size = 0;
    edited_user.all_group_ids.list = NULL;

    edited_user_dm_object.m_homedir = "/root";

    add_user_to_dm(get_test_datamodel(), &edited_user_dm_object, &p_user_dm_obj);
    amxc_var_t* p_event_variant = convert_user_to_amxc_var_edit_string(&test_user_dm_object,
                                                                       "X_PRPL-COM_HomeDirectory",
                                                                       "/",
                                                                       "/root");

    will_return(__wrap_sysconf_edit_user, &edited_user);
    will_return(__wrap_sysconf_edit_user, 0);

    _edit_user_on_system("dm:object-changed", p_event_variant, NULL);

    amxc_var_delete(&p_event_variant);

    amxd_object_delete(&p_user_dm_obj);

    teardown_default_dm();
}

void test_edit_user_shell(UNUSED void** state) {
    userdata_t edited_user;
    user_dm_object_t edited_user_dm_object = test_user_dm_object;
    shell_dm_object_t new_shell_dm_object = {
        .m_index = 0,
    };
    amxd_object_t* p_user_dm_obj = NULL;
    amxd_object_t* p_shell_dm_obj = NULL;

    new_shell_dm_object.m_alias = NEW_SHELL_ALIAS;
    new_shell_dm_object.m_name = NEW_SHELL_NAME;
    new_shell_dm_object.m_enable = true;

    setup_default_dm(get_test_datamodel());

    add_shell_to_dm(get_test_datamodel(), &new_shell_dm_object, &p_shell_dm_obj);

    edited_user.user_id = test_user.user_id;
    edited_user.username = test_user.username;
    edited_user.home_dir = NULL;
    edited_user.shell_path = NEW_SHELL_NAME;
    edited_user.password = NULL;
    edited_user.primary_group_id = 0;
    edited_user.all_group_ids.size = 0;
    edited_user.all_group_ids.list = NULL;

    edited_user_dm_object.m_shell = NEW_SHELL_PATH;

    add_user_to_dm(get_test_datamodel(), &edited_user_dm_object, &p_user_dm_obj);
    amxc_var_t* p_event_variant = convert_user_to_amxc_var_edit_string(&test_user_dm_object,
                                                                       "Shell",
                                                                       DEFAULT_SHELL_PATH,
                                                                       NEW_SHELL_PATH);

    will_return(__wrap_sysconf_edit_user, &edited_user);
    will_return(__wrap_sysconf_edit_user, 0);

    _edit_user_on_system("dm:object-changed", p_event_variant, NULL);

    amxc_var_delete(&p_event_variant);

    amxd_object_delete(&p_user_dm_obj);
    amxd_object_delete(&p_shell_dm_obj);

    teardown_default_dm();
}