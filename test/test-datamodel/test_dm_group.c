#include "test_datamodel.h"
#include "test_environment.h"
#include "dm_usermanagement.h"

void test_add_group(UNUSED void** state) {
    groupdata_t group_data;
    group_dm_object_t group_dm_object;
    amxd_object_t* p_group_dm_obj = NULL;

    group_data.group_id = 987;
    group_data.groupname = "test-group";

    group_dm_object.m_alias = "testgrp";
    group_dm_object.m_index = 5;
    group_dm_object.m_group_id = group_data.group_id;
    group_dm_object.m_group_name = group_data.groupname;
    group_dm_object.m_enable = true;
    group_dm_object.m_static_group = false;
    group_dm_object.m_role_participation = "";

    add_group_to_dm(get_test_datamodel(), &group_dm_object, &p_group_dm_obj);
    amxc_var_t* p_event_variant = convert_group_to_amxc_var(&group_dm_object, true);

    will_return(__wrap_sysconf_add_group, &group_data);
    will_return(__wrap_sysconf_add_group, 0);

    _sync_group_to_system("dm:instance-added", p_event_variant, NULL);

    will_return(__wrap_sysconf_del_group, &group_data);
    will_return(__wrap_sysconf_del_group, 0);

    amxd_object_delete(&p_group_dm_obj);

    _del_group_from_system("dm:instance-removed", p_event_variant, NULL);

    amxc_var_delete(&p_event_variant);
}