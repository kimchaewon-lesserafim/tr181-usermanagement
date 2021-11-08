/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2021 SoftAtHome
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
#include "dm_usermanagement.h"

#include "usermanagement.h"
#include "usermanagement_sysconf.h"
#include "usermanagement_util.h"

#include <amxd/amxd_object.h>
#include <string.h>
#include <stdio.h>

#include <stdlib.h>

#define INSTANCE_ADDED_EVENT_NAME "dm:instance-added"
#define INSTANCE_REMOVED_EVENT_NAME "dm:instance-removed"
#define OBJECT_CHANGED_EVENT_NAME "dm:object-changed"

#define USER_PATH_PREFIX "Users.User."
#define USER_PATH_PREFIX_LEN 11

#define TRACE_I_EVENT(f_name, e_name) \
    SAH_TRACEZ_INFO(ME, "Called event handler '%s' on event '%s'", f_name, e_name)
#define TRACE_W_WKOE(expected, got) \
    SAH_TRACEZ_WARNING(ME, \
                       "Called event handler for wrong kind of event. Expected '%s', got '%s'", \
                       expected, \
                       got);


static int32_t fill_userdata_groups(gid_list_t* const p_to_fill,
                                    amxd_object_t* p_root_object,
                                    amxc_llist_t* p_user_groups) {
    int32_t retval = -1;
    p_to_fill->list = (gid_t*) calloc(amxc_llist_size(p_user_groups), sizeof(gid_t));
    size_t i = 0;

    amxc_llist_iterate(it, p_user_groups) {
        amxd_status_t status = amxd_status_ok;
        bool group_is_system_group = false;
        const amxc_var_t* const group_path_variant = amxc_var_from_llist_it(it);
        amxc_var_t group_parameters;
        amxd_object_t* const group_object = amxd_object_findf(p_root_object,
                                                              "%s",
                                                              GET_CHAR(group_path_variant,
                                                                       NULL));

        amxc_var_init(&group_parameters);
        amxd_object_get_params(group_object, &group_parameters, amxd_dm_access_private);
        group_is_system_group = is_system_group(&group_parameters);
        amxc_var_clean(&group_parameters);
        if(!group_is_system_group) {
            continue;
        }

        p_to_fill->list[i] = amxd_object_get_value(uint32_t,
                                                   group_object,
                                                   "GroupID",
                                                   &status);
        if(status != amxd_status_ok) {
            SAH_TRACEZ_ERROR(ME, "Failed to fetch ID of Group form datamodel");
            goto leave;
        }
        i++;
    }

    if(i == 0) {
        SAH_TRACEZ_ERROR(ME, "GroupParticipation of User contains no valid Groups");
        goto leave;
    }

    p_to_fill->size = i;

    retval = 0;

leave:
    if(retval != 0) {
        free(p_to_fill->list);
    }
    return retval;
}

static int32_t fill_userdata(userdata_t* const to_fill,
                             const amxc_var_t* const data) {
    int32_t retval = -1;
    const amxc_var_t* const user_parameters = amxc_var_get_path(data,
                                                                "parameters",
                                                                AMXC_VAR_FLAG_DEFAULT);
    const char* user_path = GET_CHAR(data, "object");
    const char* user_shell_path = NULL;
    char* buf = NULL;
    amxd_object_t* root_object = NULL;
    amxd_object_t* user_object = NULL;
    amxd_object_t* shell_object = NULL;
    amxc_llist_t* user_groups_llist = NULL;

    const char* name = GET_CHAR(data, "name");
    if(strcmp(user_path, USER_PATH_PREFIX) == 0) {
        buf = (char*) calloc(USER_PATH_PREFIX_LEN + strlen(name) + 1, sizeof(char));
        sprintf(buf, "Users.User.%s", name);
        user_path = buf;
    }

    root_object = amxd_dm_get_root(usermanagement_get_dm());
    user_object = amxd_object_findf(root_object, "%s", user_path);
    to_fill->user_id = GET_UINT32(user_parameters, "UserID");
    to_fill->username = GET_CHAR(user_parameters, "Username");
    to_fill->password = GET_CHAR(amxd_object_get_param_value(user_object, "Password"), NULL);

    user_shell_path = GET_CHAR(user_parameters, "Shell");
    shell_object = amxd_object_findf(root_object, "%s", user_shell_path);
    to_fill->shell_path = GET_CHAR(amxd_object_get_param_value(shell_object, "Name"), NULL);

    user_groups_llist = amxc_var_dyncast(amxc_llist_t,
                                         amxc_var_get_key(user_parameters,
                                                          "GroupParticipation",
                                                          AMXC_VAR_FLAG_DEFAULT));

    if(fill_userdata_groups(&to_fill->all_group_ids_list,
                            root_object,
                            user_groups_llist) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to fill Groups of User");
        goto leave;
    }

    to_fill->primary_group_id = to_fill->all_group_ids_list.list[0];

    retval = 0;

leave:
    if(user_groups_llist != NULL) {
        delete_llist_and_contents(&user_groups_llist);
        user_groups_llist = NULL;
    }
    if(buf != NULL) {
        free(buf);
        buf = NULL;
    }
    return retval;
}

static void clean_userdata(userdata_t* const to_clean) {
    if(to_clean == NULL) {
        return;
    }
    free(to_clean->all_group_ids_list.list);
}

static int32_t fill_groupdata(groupdata_t* const to_fill,
                              const amxc_var_t* const data) {
    const amxc_var_t* const parameters = amxc_var_get_path(data,
                                                           "parameters",
                                                           AMXC_VAR_FLAG_DEFAULT);
    to_fill->groupname = GET_CHAR(parameters, "Groupname");
    to_fill->group_id = GET_UINT32(parameters, "GroupID");
    return 0;
}

void _sync_user_to_system(const char* const event_name,
                          const amxc_var_t* event_data,
                          UNUSED void* const priv) {
    userdata_t userdata;

    TRACE_I_EVENT("sync_user_to_system", event_name);

    if(strcmp(event_name, INSTANCE_ADDED_EVENT_NAME) != 0) {
        TRACE_W_WKOE(INSTANCE_ADDED_EVENT_NAME, event_name);
        return;
    }

    if(!is_system_user(GET_ARG(event_data, "parameters"))) {
        goto leave;
    }

    if(fill_userdata(&userdata, event_data) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to fill User data. User will not be synced.");
        goto leave;
    }

    if(sysconf_add_user(&userdata) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to add User to system.");
    }

    clean_userdata(&userdata);

leave:
    return;
}

void _sync_group_to_system(const char* const event_name,
                           const amxc_var_t* event_data,
                           UNUSED void* const priv) {
    groupdata_t group_data;

    TRACE_I_EVENT("sync_group_to_system", event_name);

    if(strcmp(event_name, INSTANCE_ADDED_EVENT_NAME) != 0) {
        TRACE_W_WKOE(INSTANCE_ADDED_EVENT_NAME, event_name);
        return;
    }

    if(!is_system_group(GET_ARG(event_data, "parameters"))) {
        return;
    }

    fill_groupdata(&group_data, event_data);

    if(sysconf_add_group(&group_data) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to add Group to system");
    }
}

void _edit_user_on_system(const char* const event_name,
                          const amxc_var_t* event_data,
                          UNUSED void* const priv) {
    userdata_t userdata;
    amxc_var_t* object_parameters = NULL;
    amxc_var_t* event_data_copy = NULL;
    amxc_var_t* old_event_data_params = NULL;
    amxd_object_t* user_object = NULL;

    TRACE_I_EVENT("edit_user_on_system", event_name);

    if(strcmp(event_name, OBJECT_CHANGED_EVENT_NAME) != 0) {
        TRACE_W_WKOE(OBJECT_CHANGED_EVENT_NAME, event_name);
        return;
    }

    user_object = amxd_object_findf(amxd_dm_get_root(usermanagement_get_dm()),
                                    "%s",
                                    GET_CHAR(event_data, "path"));

    amxc_var_new(&event_data_copy);
    amxc_var_copy(event_data_copy, event_data);

    old_event_data_params = amxc_var_take_key(event_data_copy, "parameters");
    amxc_var_delete(&old_event_data_params);

    amxc_var_new(&object_parameters);
    amxd_object_get_params(user_object, object_parameters, amxd_dm_access_private);

    amxc_var_set_key(event_data_copy,
                     "parameters",
                     object_parameters,
                     AMXC_VAR_FLAG_DEFAULT);

    if(!is_system_user(object_parameters)) {
        goto leave;
    }

    if(fill_userdata(&userdata, event_data_copy) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to fill user data");
        return;
    }

    if(sysconf_edit_user(&userdata) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to edit User on system");
    }

    clean_userdata(&userdata);

leave:
    amxc_var_delete(&event_data_copy);
    return;
}

void _edit_group_on_system(const char* const event_name,
                           const amxc_var_t* event_data,
                           UNUSED void* const priv) {
    groupdata_t groupdata;

    TRACE_I_EVENT("edit_group_on_system", event_name);

    if(strcmp(event_name, OBJECT_CHANGED_EVENT_NAME) != 0) {
        TRACE_W_WKOE(OBJECT_CHANGED_EVENT_NAME, event_name);
        return;
    }

    if(!is_system_group(GET_ARG(event_data, "parameters"))) {
        return; // nothing to edit
    }

    fill_groupdata(&groupdata, event_data);

    if(sysconf_edit_group(&groupdata) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to edit Group on system");
    }
}

void _del_user_from_system(const char* const event_name,
                           const amxc_var_t* event_data,
                           UNUSED void* const priv) {
    userdata_t userdata;

    TRACE_I_EVENT("del_user_from_system", event_name);

    if(strcmp(event_name, INSTANCE_REMOVED_EVENT_NAME) != 0) {
        TRACE_W_WKOE(INSTANCE_REMOVED_EVENT_NAME, event_name);
        return;
    }

    if(!is_system_user(GET_ARG(event_data, "parameters"))) {
        return; // nothing to delete
    }

    if(fill_userdata(&userdata, event_data) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to fill user data");
        return;
    }

    if(sysconf_del_user(&userdata) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to delete User from system");
    }

    clean_userdata(&userdata);
}

void _del_group_from_system(const char* const event_name,
                            const amxc_var_t* event_data,
                            UNUSED void* const priv) {
    groupdata_t groupdata;

    TRACE_I_EVENT("del_group_from_system", event_name);

    if(strcmp(event_name, INSTANCE_REMOVED_EVENT_NAME) != 0) {
        TRACE_W_WKOE(INSTANCE_REMOVED_EVENT_NAME, event_name);
        return;
    }

    if(!is_system_group(GET_ARG(event_data, "parameters"))) {
        return;
    }

    fill_groupdata(&groupdata, event_data);

    if(sysconf_del_group(&groupdata) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to delete Group from system");
    }
}
