#include "test_environment.h"

#include <amxd/amxd_object.h>

#include <stdarg.h>
#include <setjmp.h>
#include <stdlib.h>
#include <cmocka.h>

static const group_dm_object_t default_group = {
    .m_index = 0,
    .m_alias = DEFAULT_GROUP_ALIAS,
    .m_group_id = DEFAULT_GROUP_ID,
    .m_group_name = DEFAULT_GROUPNAME,
    .m_enable = true,
    .m_static_group = false,
    .m_role_participation = "",
};

static const shell_dm_object_t default_shell = {
    .m_index = 0,
    .m_alias = DEFAULT_SHELL_ALIAS,
    .m_name = DEFAULT_SHELL_NAME,
    .m_enable = true,
};

void add_group_to_dm(amxd_dm_t* p_dm, const group_dm_object_t* p_group, amxd_object_t** pp_new_group) {
    amxd_object_t* p_root_obj = amxd_dm_get_root(p_dm);
    amxd_object_t* p_grp_template_obj = amxd_object_findf(p_root_obj, "Users.Group.");
    amxc_var_t* p_param_variant;

    amxc_var_new(&p_param_variant);
    amxc_var_set_type(p_param_variant, AMXC_VAR_ID_HTABLE);
    fill_group_parameters(p_param_variant, p_group, true);

    amxd_status_t status = amxd_object_add_instance(pp_new_group, p_grp_template_obj, p_group->m_alias, p_group->m_index, p_param_variant);
    assert_int_equal(status, amxd_status_ok);

    amxc_var_delete(&p_param_variant);
}

void add_user_to_dm(amxd_dm_t* p_dm, const user_dm_object_t* p_user, amxd_object_t** pp_user_obj) {
    amxd_object_t* p_root_obj = amxd_dm_get_root(p_dm);
    amxd_object_t* p_user_template_obj = amxd_object_findf(p_root_obj, "Users.User.");
    amxc_var_t* p_param_variant;

    amxc_var_new(&p_param_variant);
    amxc_var_set_type(p_param_variant, AMXC_VAR_ID_HTABLE);
    fill_user_parameters(p_param_variant, p_user);

    amxd_status_t status = amxd_object_add_instance(pp_user_obj, p_user_template_obj, p_user->m_alias, p_user->m_index, p_param_variant);
    assert_int_equal(status, amxd_status_ok);

    amxc_var_delete(&p_param_variant);
}

void add_shell_to_dm(amxd_dm_t* p_dm, const shell_dm_object_t* p_shell, amxd_object_t** pp_shell_object) {
    amxd_object_t* p_root_obj = amxd_dm_get_root(p_dm);
    amxd_object_t* p_shell_template_obj = amxd_object_findf(p_root_obj, "Users.SupportedShell.");
    amxc_var_t* p_param_variant;

    amxc_var_new(&p_param_variant);
    amxc_var_set_type(p_param_variant, AMXC_VAR_ID_HTABLE);
    fill_shell_parameters(p_param_variant, p_shell);

    amxd_status_t status = amxd_object_add_instance(pp_shell_object, p_shell_template_obj, p_shell->m_alias, p_shell->m_index, p_param_variant);
    assert_int_equal(status, amxd_status_ok);

    amxc_var_delete(&p_param_variant);
}

static amxd_object_t* p_default_group_obj = NULL;
static amxd_object_t* p_default_shell_obj = NULL;

void setup_default_dm(amxd_dm_t* p_dm) {
    add_group_to_dm(p_dm, &default_group, &p_default_group_obj);
    add_shell_to_dm(p_dm, &default_shell, &p_default_shell_obj);
}

void teardown_default_dm() {
    amxd_object_delete(&p_default_group_obj);
    amxd_object_delete(&p_default_shell_obj);
}