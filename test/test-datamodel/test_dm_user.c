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