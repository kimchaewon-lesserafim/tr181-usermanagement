#include "test_datamodel.h"
#include "test_environment.h"
#include "dm_usermanagement.h"

#include <amxd/amxd_transaction.h>

void test_check_update_id(UNUSED void** state) {
    groupdata_t group_data;
    group_dm_object_t group_dm_object;
    amxd_object_t* p_group_dm_obj = NULL;

    group_data.group_id = 1112;
    group_data.groupname = "third-group";

    group_dm_object.m_alias = "thirdgroup";
    group_dm_object.m_index = 66;
    group_dm_object.m_group_id = group_data.group_id;
    group_dm_object.m_group_name = group_data.groupname;
    group_dm_object.m_enable = true;
    group_dm_object.m_static_group = true;
    group_dm_object.m_role_participation = "";

    add_group_to_dm(get_test_datamodel(), &group_dm_object, &p_group_dm_obj);

    amxc_var_t str_var;
    amxc_var_init(&str_var);
    amxc_var_set_type(&str_var, AMXC_VAR_ID_CSTRING);
    amxc_var_set(cstring_t, &str_var, "GroupID");

    amxd_dm_t* p_dm = get_test_datamodel();
    amxd_object_t* p_root = amxd_dm_get_root(p_dm);
    amxd_object_t* p_group_obj = amxd_object_findf(p_root, "Users.Group.");

    // test same id
    group_dm_object.m_alias = "fourthgroup";
    group_dm_object.m_group_name = "fourthgroup";
    group_dm_object.m_index = 67;

    amxc_var_t* p_event_variant = convert_group_to_amxc_var(&group_dm_object, true);

    assert_int_equal(_add_instance(p_group_obj,
                                   NULL,
                                   action_object_add_inst,
                                   p_event_variant,
                                   p_event_variant,
                                   &str_var),
                     amxd_status_duplicate);

    amxc_var_delete(&p_event_variant);

    // test same index
    group_data.group_id = 1112;
    group_data.groupname = "third-group";

    group_dm_object.m_alias = "thirdgroup";
    group_dm_object.m_index = 66;
    group_dm_object.m_group_id = group_data.group_id;
    group_dm_object.m_group_name = group_data.groupname;

    p_event_variant = convert_group_to_amxc_var(&group_dm_object, true);

    assert_int_equal(_add_instance(p_group_obj,
                                   NULL,
                                   action_object_add_inst,
                                   p_event_variant,
                                   p_event_variant,
                                   &str_var),
                     amxd_status_ok);

    amxc_var_delete(&p_event_variant);

    //test no id
    group_data.groupname = "fourth-group";

    group_dm_object.m_alias = "fourthgroup";
    group_dm_object.m_index = 68;
    group_dm_object.m_group_name = group_data.groupname;

    p_event_variant = convert_group_to_amxc_var(&group_dm_object, false);

    assert_int_equal(_add_instance(p_group_obj,
                                   NULL,
                                   action_object_add_inst,
                                   p_event_variant,
                                   p_event_variant,
                                   &str_var),
                     amxd_status_ok);

    amxd_object_delete(&p_group_dm_obj);
    amxc_var_delete(&p_event_variant);
    amxc_var_clean(&str_var);
}