/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2023 SoftAtHome
**
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** conditions are met:
**
** 1. Redistributions of source code must retain the above copyright
** notice, this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above
** copyright notice, this list of conditions and the following
** disclaimer in the documentation and/or other materials provided
** with the distribution.
**
** Subject to the terms and conditions of this license, each
** copyright holder and contributor hereby grants to those receiving
** rights under this license a perpetual, worldwide, non-exclusive,
** no-charge, royalty-free, irrevocable (except for failure to
** satisfy the conditions of this license) patent license to make,
** have made, use, offer to sell, sell, import, and otherwise
** transfer this software, where such license applies only to those
** patent claims, already acquired or hereafter acquired, licensable
** by such copyright holder or contributor that are necessarily
** infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright
** holders and non-copyrightable additions of contributors, in
** source or binary form) alone; or
**
** (b) combination of their Contribution(s) with the work of
** authorship to which such Contribution(s) was added by such
** copyright holder or contributor, if, at the time the Contribution
** is added, such addition causes such combination to be necessarily
** infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any
** copyright holder or contributor is granted under this license,
** whether expressly, by implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
** CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
** INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
** MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
** DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR
** CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
** USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
** AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
** LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
** ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/
#include "test_datamodel.h"
#include "test_environment.h"
#include "dm_usermanagement.h"

#define ME "dm"

static amxd_object_t* dm_get_group_instance(const char* groupname) {
    amxd_object_t* groups = NULL;
    amxd_object_t* group = NULL;

    when_null(groupname, exit);
    groups = amxd_dm_findf(get_test_datamodel(), "Users.Group.");
    when_null_trace(groups, exit, INFO, "Group object is NULL");
    group = amxd_object_findf(groups, "[" "Groupname" " == '%s']", groupname);
    when_null_trace(group, exit, INFO, "Failed to find user with Groupname = %s", groupname);
exit:
    return group;
}

void test_add_group(UNUSED void** state) {
    groupdata_t group_data;
    group_dm_object_t group_dm_object;
    amxd_object_t* p_group_dm_obj = NULL;
    amxd_object_t* group = NULL;

    group_data.group_id = 987;
    group_data.groupname = "test-group";
    group_data.role_paths = "Users.Role.test-role.";

    group_dm_object.m_alias = "testgrp";
    group_dm_object.m_index = 5;
    group_dm_object.m_group_id = group_data.group_id;
    group_dm_object.m_group_name = group_data.groupname;
    group_dm_object.m_enable = true;
    group_dm_object.m_static_group = false;
    group_dm_object.m_role_participation = "Users.Role.test-role.";

    add_group_to_dm(get_test_datamodel(), &group_dm_object, &p_group_dm_obj);
    amxc_var_t* p_event_variant = convert_group_to_amxc_var(&group_dm_object, true);

    will_return(__wrap_sysconf_add_group, &group_data);
    will_return(__wrap_sysconf_add_group, 0);

    _sync_group_to_system("dm:instance-added", p_event_variant, NULL);

    will_return(__wrap_sysconf_del_group, &group_data);
    will_return(__wrap_sysconf_del_group, 0);

    group = dm_get_group_instance("test-group");

    assert_string_equal("Users.Role.test-role.", GET_CHAR(amxd_object_get_param_value(group, DM_ROLE_PARTICIPATION_NAME), NULL));

    amxd_object_delete(&p_group_dm_obj);
    _del_group_from_system("dm:instance-removed", p_event_variant, NULL);
    amxc_var_delete(&p_event_variant);
}

void test_add_group_with_empty_role(UNUSED void** state) {
    groupdata_t group_data;
    group_dm_object_t group_dm_object;
    amxd_object_t* p_group_dm_obj = NULL;
    amxd_object_t* group = NULL;

    group_data.group_id = 987;
    group_data.groupname = "test-group";
    group_data.role_paths = "";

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

    group = dm_get_group_instance("test-group");

    assert_string_equal("Users.Role.untrusted-role.", GET_CHAR(amxd_object_get_param_value(group, DM_ROLE_PARTICIPATION_NAME), NULL));

    amxd_object_delete(&p_group_dm_obj);
    _del_group_from_system("dm:instance-removed", p_event_variant, NULL);
    amxc_var_delete(&p_event_variant);
}