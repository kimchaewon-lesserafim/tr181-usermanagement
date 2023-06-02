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
#include "dm_usermanagement.h"

#include "usermanagement.h"
#include "usermanagement_sysconf.h"
#include "usermanagement_util.h"

#include <amxd/amxd_object.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define DM_HOMEDIRECTORY_PREFIX "X_PRPL-COM_"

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


static int32_t fill_userdata_groups(userdata_t* const p_to_fill,
                                    const amxc_var_t* const group_path_csvlist) {
    SAH_TRACE_IN();
    int32_t retval = -1;
    amxd_object_t* p_root_object = usermanagement_get_root();
    amxc_llist_t* p_user_groups = amxc_var_dyncast(amxc_llist_t, group_path_csvlist);
    size_t i = 0;

    when_null_trace(p_to_fill, exit, ERROR, "No userdata provided");

    free(p_to_fill->all_group_ids.list);
    p_to_fill->all_group_ids.list = (gid_t*) calloc(amxc_llist_size(p_user_groups), sizeof(gid_t));

    amxc_llist_iterate(it, p_user_groups) {
        amxd_status_t status = amxd_status_ok;
        const amxc_var_t* const group_path_variant = amxc_var_from_llist_it(it);
        amxd_object_t* const group_object = amxd_object_findf(p_root_object,
                                                              "%s",
                                                              GET_CHAR(group_path_variant,
                                                                       NULL));
        uint32_t new_gid = amxd_object_get_value(uint32_t,
                                                 group_object,
                                                 "GroupID",
                                                 &status);

        if(status != amxd_status_ok) {
            SAH_TRACEZ_WARNING(ME, "Failed to fetch ID of Group from datamodel");
            continue;
        }

        p_to_fill->all_group_ids.list[i] = new_gid;

        i++;
    }

    when_true_trace(i == 0, exit, ERROR, "GroupParticipation of User contains no valid Groups");

    p_to_fill->all_group_ids.size = i;
    p_to_fill->primary_group_id = p_to_fill->all_group_ids.list[0];
    retval = 0;

exit:
    amxc_llist_delete(&p_user_groups, &delete_variant_from_llist_it);
    if(retval != 0) {
        free(p_to_fill->all_group_ids.list);
        p_to_fill->all_group_ids.list = NULL;
    }
    SAH_TRACE_OUT();
    return retval;
}

static int32_t fill_userdata_shell(userdata_t* p_to_fill, const amxc_var_t* const p_shell_path) {
    SAH_TRACE_IN();
    int32_t rv = -1;
    amxd_object_t* p_shell_object = NULL;

    when_null_trace(p_to_fill, exit, ERROR, "No userdata provided");
    when_null_trace(p_shell_path, exit, ERROR, "No shell path provided");

    p_shell_object = amxd_object_findf(usermanagement_get_root(),
                                       "%s",
                                       GET_CHAR(p_shell_path, NULL));
    p_to_fill->shell_path = GET_CHAR(amxd_object_get_param_value(p_shell_object, "Name"), NULL);
    rv = 0;

exit:
    SAH_TRACE_OUT();
    return rv;
}

static int32_t fill_userdata_homedir(userdata_t* p_to_fill, const amxc_var_t* const p_home_dir) {
    SAH_TRACE_IN();
    int retval = -1;

    when_null_trace(p_to_fill, exit, ERROR, "No userdata provided");
    when_null_trace(p_home_dir, exit, ERROR, "No path to home directory provided");

    p_to_fill->home_dir = GET_CHAR(p_home_dir, NULL);
    retval = 0;

exit:
    SAH_TRACE_OUT();
    return retval;
}

static int32_t fill_userdata_id(userdata_t* const p_to_fill,
                                const amxc_var_t* const p_id_params) {
    SAH_TRACE_IN();
    int32_t retval = -1;

    when_null_trace(p_to_fill, exit, ERROR, "No userdata provided");
    when_null_trace(p_id_params, exit, ERROR, "No user ID information provided");

    p_to_fill->user_id = GET_UINT32(p_id_params, "UserID");
    p_to_fill->username = GET_CHAR(p_id_params, "Username");

    retval = 0;

exit:
    SAH_TRACE_OUT();
    return retval;
}

static int32_t fill_userdata(userdata_t* const to_fill,
                             const amxc_var_t* const data) {
    SAH_TRACE_IN();
    int32_t retval = -1;
    const amxc_var_t* const user_parameters = amxc_var_get_path(data,
                                                                "parameters",
                                                                AMXC_VAR_FLAG_DEFAULT);
    const char* user_path = GET_CHAR(data, "object");
    char* buf = NULL;
    amxd_object_t* root_object = NULL;
    amxd_object_t* user_object = NULL;
    const amxc_var_t* p_shell_path = NULL;
    const amxc_var_t* p_home_dir = NULL;
    const amxc_var_t* user_group_csvlist = NULL;
    const char* name = GET_CHAR(data, "name");

    when_null_trace(to_fill, exit, ERROR, "No userdata to fill provided");
    when_null_trace(user_path, exit, ERROR, "No user path found");
    if(strcmp(user_path, USER_PATH_PREFIX) == 0) {
        buf = (char*) calloc(USER_PATH_PREFIX_LEN + strlen(name) + 1, sizeof(char));
        sprintf(buf, "Users.User.%s", name);
        user_path = buf;
    }

    root_object = amxd_dm_get_root(usermanagement_get_dm());
    user_object = amxd_object_findf(root_object, "%s", user_path);
    fill_userdata_id(to_fill, user_parameters);
    to_fill->password = GET_CHAR(amxd_object_get_param_value(user_object, "Password"),
                                 NULL);

    p_shell_path = amxc_var_get_key(user_parameters,
                                    "Shell",
                                    AMXC_VAR_FLAG_DEFAULT);
    when_failed_trace(fill_userdata_shell(to_fill, p_shell_path),
                      exit,
                      ERROR,
                      "Failed to fill Shell of User");

    p_home_dir = amxd_object_get_param_value(user_object, DM_HOMEDIRECTORY_PREFIX "HomeDirectory");
    when_failed_trace(fill_userdata_homedir(to_fill, p_home_dir),
                      exit,
                      ERROR,
                      "Failed to fill home directory of user");

    user_group_csvlist = amxc_var_get_key(user_parameters,
                                          "GroupParticipation",
                                          AMXC_VAR_FLAG_DEFAULT);
    retval = fill_userdata_groups(to_fill, user_group_csvlist);
    when_failed_trace(retval, exit, ERROR, "Failed to fill Groups of User");

exit:
    free(buf);
    buf = NULL;
    SAH_TRACE_OUT();
    return retval;
}

static int32_t fill_userdata_edit(userdata_t* p_to_fill,
                                  const char* const field_name,
                                  const amxc_var_t* const p_value) {
    SAH_TRACE_IN();
    int32_t retval = -1;
    const amxc_var_t* p_new_value_var;

    when_null_trace(p_to_fill, exit, ERROR, "No userdata to fill provided");
    when_null_trace(field_name, exit, ERROR, "No field name provided");
    when_null_trace(p_value, exit, ERROR, "No value provided");

    p_new_value_var = amxc_var_get_key(p_value, "to", AMXC_VAR_FLAG_DEFAULT);

    if(strcmp(field_name, "Password") == 0) {
        p_to_fill->password = GET_CHAR(p_new_value_var, NULL);
        retval = 0;
    } else if(strcmp(field_name, "GroupParticipation") == 0) {
        retval = fill_userdata_groups(p_to_fill, p_new_value_var);
    } else if(strcmp(field_name, "Shell") == 0) {
        retval = fill_userdata_shell(p_to_fill, p_new_value_var);
    } else if(strcmp(field_name, DM_HOMEDIRECTORY_PREFIX "HomeDirectory") == 0) {
        retval = fill_userdata_homedir(p_to_fill, p_new_value_var);
    }

exit:
    SAH_TRACE_OUT();
    return retval;
}

static void clean_userdata(userdata_t* const to_clean) {
    SAH_TRACE_IN();
    when_null(to_clean, exit);

    free(to_clean->all_group_ids.list);

exit:
    SAH_TRACE_OUT();
    return;
}

static void init_userdata(userdata_t* const to_init) {
    SAH_TRACE_IN();

    when_null_trace(to_init, exit, ERROR, "No userdata to initialize provided");

    to_init->user_id = 0;
    to_init->username = NULL;
    to_init->password = NULL;
    to_init->home_dir = NULL;
    to_init->shell_path = NULL;
    to_init->primary_group_id = 0;
    to_init->all_group_ids.size = 0;
    to_init->all_group_ids.list = NULL;

exit:
    SAH_TRACE_OUT();
}

static int32_t fill_groupdata(groupdata_t* const to_fill,
                              const amxc_var_t* const data) {
    SAH_TRACE_IN();
    int32_t rv = -1;
    const amxc_var_t* const parameters = amxc_var_get_path(data,
                                                           "parameters",
                                                           AMXC_VAR_FLAG_DEFAULT);
    when_null_trace(to_fill, exit, ERROR, "No group data to fill provided");

    to_fill->groupname = GET_CHAR(parameters, "Groupname");
    to_fill->group_id = GET_UINT32(parameters, "GroupID");
    rv = 0;
exit:
    SAH_TRACE_OUT();
    return rv;
}

void _sync_user_to_system(const char* const event_name,
                          const amxc_var_t* event_data,
                          UNUSED void* const priv) {
    SAH_TRACE_IN();
    userdata_t userdata;
    int rv = 0;
    TRACE_I_EVENT("sync_user_to_system", event_name);

    if(strcmp(event_name, INSTANCE_ADDED_EVENT_NAME) != 0) {
        TRACE_W_WKOE(INSTANCE_ADDED_EVENT_NAME, event_name);
        goto exit;
    }

    init_userdata(&userdata);

    if(fill_userdata(&userdata, event_data) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to fill User data. User will not be synced.");
        goto exit;
    }

    rv = sysconf_add_user(&userdata);
    if(rv == ENTRY_EXISTS) {
        SAH_TRACEZ_INFO(ME, "User already exists in the system.");
    } else if(rv != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to add User to system.");
    }

    clean_userdata(&userdata);

exit:
    SAH_TRACE_OUT();
    return;
}

void _sync_group_to_system(const char* const event_name,
                           const amxc_var_t* event_data,
                           UNUSED void* const priv) {
    SAH_TRACE_IN();
    groupdata_t group_data;
    int rv = 0;

    TRACE_I_EVENT("sync_group_to_system", event_name);

    if(strcmp(event_name, INSTANCE_ADDED_EVENT_NAME) != 0) {
        TRACE_W_WKOE(INSTANCE_ADDED_EVENT_NAME, event_name);
        goto exit;
    }

    fill_groupdata(&group_data, event_data);

    rv = sysconf_add_group(&group_data);
    if(rv == ENTRY_EXISTS) {
        SAH_TRACEZ_INFO(ME, "Group already exists in the system");
    } else if(rv != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to add Group to system");
    }
exit:
    SAH_TRACE_OUT();
}

static inline bool userdata_is_empty(const userdata_t user_data) {
    SAH_TRACE_IN();
    bool rv = user_data.password == NULL &&
        user_data.home_dir == NULL &&
        user_data.shell_path == NULL &&
        user_data.all_group_ids.list == NULL;
    SAH_TRACE_OUT();
    return rv;
}

void _edit_user_on_system(const char* const event_name,
                          const amxc_var_t* event_data,
                          UNUSED void* const priv) {
    SAH_TRACE_IN();
    userdata_t userdata;
    amxd_object_t* p_user_object = NULL;
    const amxc_htable_t* p_parameters = NULL;

    TRACE_I_EVENT("edit_user_on_system", event_name);

    init_userdata(&userdata);

    if(strcmp(event_name, OBJECT_CHANGED_EVENT_NAME) != 0) {
        TRACE_W_WKOE(OBJECT_CHANGED_EVENT_NAME, event_name);
        goto exit;
    }

    p_user_object = amxd_object_findf(amxd_dm_get_root(usermanagement_get_dm()),
                                      "%s",
                                      GET_CHAR(event_data, "path"));

    userdata.user_id = GET_UINT32(amxd_object_get_param_value(p_user_object, "UserID"), NULL);
    userdata.username = GET_CHAR(amxd_object_get_param_value(p_user_object, "Username"), NULL);

    p_parameters = amxc_var_constcast(amxc_htable_t, GETP_ARG(event_data, "parameters"));
    amxc_htable_for_each(hit, p_parameters) {
        const amxc_var_t* p_parameter_value = amxc_var_from_htable_it(hit);
        const char* const parameter_name = amxc_htable_it_get_key(hit);

        if(fill_userdata_edit(&userdata, parameter_name, p_parameter_value) != 0) {
            goto exit;
        }
    }

    if(userdata_is_empty(userdata)) {
        goto exit;
    }

    if(sysconf_edit_user(&userdata) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to edit User on system");
    }

exit:
    clean_userdata(&userdata);
    SAH_TRACE_OUT();
    return;
}

void _del_user_from_system(const char* const event_name,
                           const amxc_var_t* event_data,
                           UNUSED void* const priv) {
    SAH_TRACE_IN();
    userdata_t userdata;

    TRACE_I_EVENT("del_user_from_system", event_name);

    if(strcmp(event_name, INSTANCE_REMOVED_EVENT_NAME) != 0) {
        TRACE_W_WKOE(INSTANCE_REMOVED_EVENT_NAME, event_name);
        goto exit;
    }

    init_userdata(&userdata);
    if(fill_userdata_id(&userdata, GET_ARG(event_data, "parameters")) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to fill user data");
        goto exit;
    }

    if(sysconf_del_user(&userdata) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to delete User from system");
    }

    clean_userdata(&userdata);
exit:
    SAH_TRACE_OUT();
}

void _del_group_from_system(const char* const event_name,
                            const amxc_var_t* event_data,
                            UNUSED void* const priv) {
    SAH_TRACE_IN();
    groupdata_t groupdata;

    TRACE_I_EVENT("del_group_from_system", event_name);

    if(strcmp(event_name, INSTANCE_REMOVED_EVENT_NAME) != 0) {
        TRACE_W_WKOE(INSTANCE_REMOVED_EVENT_NAME, event_name);
        goto exit;
    }

    fill_groupdata(&groupdata, event_data);

    if(sysconf_del_group(&groupdata) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to delete Group from system");
    }
exit:
    SAH_TRACE_OUT();
}
