#include "test_datamodel.h"
#include "test_environment.h"
#include "dm_usermanagement.h"

#include <stdio.h>

void test_check_delete_group(UNUSED void** state) {
    groupdata_t group_data;
    group_dm_object_t group_dm_object;
    amxd_object_t* p_group_dm_obj = NULL;

    group_data.group_id = 1111;
    group_data.groupname = "second-group";

    group_dm_object.m_alias = "secondgroup";
    group_dm_object.m_index = 66;
    group_dm_object.m_group_id = group_data.group_id;
    group_dm_object.m_group_name = group_data.groupname;
    group_dm_object.m_enable = true;
    group_dm_object.m_static_group = true;
    group_dm_object.m_role_participation = "";

    add_group_to_dm(get_test_datamodel(), &group_dm_object, &p_group_dm_obj);
    amxc_var_t* p_event_variant = convert_group_to_amxc_var(&group_dm_object, true);

    amxc_var_t str_var;
    amxc_var_init(&str_var);
    amxc_var_set_type(&str_var, AMXC_VAR_ID_CSTRING);
    amxc_var_set(cstring_t, &str_var, "StaticGroup");

    amxd_dm_t* p_dm = get_test_datamodel();
    amxd_object_t* p_root = amxd_dm_get_root(p_dm);
    amxd_object_t* p_group_obj = amxd_object_findf(p_root, "Users.Group.");

    assert_int_equal(_delete_instance_if_false(p_group_obj,
                                               NULL,
                                               action_object_del_inst,
                                               p_event_variant,
                                               NULL,
                                               &str_var),
                     amxd_status_invalid_action);

    amxd_object_delete(&p_group_dm_obj);
    amxc_var_delete(&p_event_variant);
    amxc_var_clean(&str_var);
}