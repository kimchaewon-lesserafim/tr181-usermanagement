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
#include "usermanagement_util.h"

#include "usermanagement.h"
#include <string.h>
#include <amxd/amxd_object.h>

static void delete_variant_from_llist_it(amxc_llist_it_t* it) {
    amxc_var_t* variant = amxc_var_from_llist_it(it);
    amxc_var_delete(&variant);
}

static void delete_variant_from_htable_it(UNUSED const char* name,
                                          amxc_htable_it_t* it) {
    amxc_var_t* variant = amxc_var_from_htable_it(it);
    amxc_var_delete(&variant);
}

void delete_llist_and_contents(amxc_llist_t** const llist_to_delete) {
    amxc_llist_delete(llist_to_delete, &delete_variant_from_llist_it);
}

void delete_htable_and_contents(amxc_htable_t** const htable_to_delete) {
    amxc_htable_delete(htable_to_delete, &delete_variant_from_htable_it);
}

static void add_to_roles_from_llist_it(amxd_object_t* const root,
                                       amxc_htable_t* const htable,
                                       const amxc_llist_it_t* const it) {
    const amxc_var_t* const role_ref_variant = amxc_var_from_llist_it(it);
    const char* const role_object_name = GET_CHAR(role_ref_variant, NULL);
    amxd_object_t* const role_object = amxd_object_findf(root, "%s", role_object_name);
    amxc_var_t* role_description = NULL;
    amxc_var_new(&role_description);

    amxd_object_describe_params(role_object, role_description, amxd_dm_access_private);

    if(!amxc_htable_contains(htable, role_object_name)) {
        amxc_htable_insert(htable, role_object_name, &role_description->hit);
    } else {
        amxc_var_delete(&role_description);
    }
}

amxc_htable_t* get_all_roles_of(const amxc_var_t* const user_variant) {
    amxc_htable_t* roles_table = NULL;
    amxc_llist_t* user_roles_llist = NULL;
    amxc_llist_t* user_groups_llist = NULL;
    amxd_object_t* const root_object = amxd_dm_get_root(usermanagement_get_dm());

    amxc_htable_new(&roles_table, 10);

    user_roles_llist = amxc_var_dyncast(amxc_llist_t,
                                        amxc_var_get_key(user_variant,
                                                         "RoleParticipation",
                                                         AMXC_VAR_FLAG_DEFAULT));

    amxc_llist_iterate(it, user_roles_llist) {
        add_to_roles_from_llist_it(root_object, roles_table, it);
    }

    delete_llist_and_contents(&user_roles_llist);
    user_roles_llist = NULL;

    user_groups_llist = amxc_var_dyncast(amxc_llist_t,
                                         amxc_var_get_key(user_variant,
                                                          "GroupParticipation",
                                                          AMXC_VAR_FLAG_DEFAULT));

    amxc_llist_iterate(it, user_groups_llist) {
        const amxc_var_t* const group_ref_variant = amxc_var_from_llist_it(it);
        const char* const group_object_name = GET_CHAR(group_ref_variant, NULL);
        amxd_object_t* const group_object = amxd_object_findf(root_object,
                                                              "%s",
                                                              group_object_name);
        const amxc_var_t* group_roles_ref_variant = NULL;
        group_roles_ref_variant = amxd_object_get_param_value(group_object,
                                                              "RoleParticipation");
        amxc_llist_t* group_roles_llist = amxc_var_dyncast(amxc_llist_t,
                                                           group_roles_ref_variant);

        amxc_llist_iterate(rit, group_roles_llist) {
            add_to_roles_from_llist_it(root_object, roles_table, rit);
        }
        delete_llist_and_contents(&group_roles_llist);
        group_roles_llist = NULL;
    }

    delete_llist_and_contents(&user_groups_llist);
    user_groups_llist = NULL;

    return roles_table;
}

bool is_system_user(const amxc_var_t* const user_parameters) {
    bool is_sys_user = false;
    amxc_htable_t* all_user_roles = get_all_roles_of(user_parameters);

    amxc_htable_iterate(hit, all_user_roles) {
        const amxc_var_t* const role_variant = amxc_var_from_htable_it(hit);
        const amxc_var_t* role_name_variant = amxc_var_get_path(role_variant,
                                                                "RoleName.value",
                                                                AMXC_VAR_FLAG_DEFAULT);
        const char* role_name = GET_CHAR(role_name_variant, NULL);

        when_null(role_name, leave);
        if(strcmp(role_name, "linux-user") == 0) {
            is_sys_user = true;
            goto leave;
        }
    }

leave:
    if(all_user_roles != NULL) {
        delete_htable_and_contents(&all_user_roles);
        all_user_roles = NULL;
    }
    return is_sys_user;
}

bool is_system_group(const amxc_var_t* const group_parameters) {
    bool is_sys_group = false;

    amxc_var_t* roles_var = amxc_var_get_path(group_parameters,
                                              "RoleParticipation",
                                              AMXC_VAR_FLAG_DEFAULT);
    amxc_llist_t* roles_llist = amxc_var_dyncast(amxc_llist_t, roles_var);

    amxc_llist_iterate(it, roles_llist) {
        const amxc_var_t* const role_path_variant = amxc_var_from_llist_it(it);
        const char* const role_path = GET_CHAR(role_path_variant, NULL);

        amxd_object_t* role_object = NULL;
        role_object = amxd_object_findf(amxd_dm_get_root(usermanagement_get_dm()),
                                        "%s",
                                        role_path);
        const amxc_var_t* role_variant = amxd_object_get_param_value(role_object, "RoleName");
        const char* role_name = GET_CHAR(role_variant, NULL);

        when_null(role_name, leave);

        if(strcmp(role_name, "linux-user") == 0) {
            is_sys_group = true;
            goto leave;
        }
    }

leave:
    if(roles_llist != NULL) {
        delete_llist_and_contents(&roles_llist);
        roles_llist = NULL;
    }
    return is_sys_group;
}