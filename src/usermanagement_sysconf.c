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
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "usermanagement_sysconf.h"

#include "usermanagement_util.h"
#include "db_entry.h"
#include "grp_entry.h"
#include "pwd_entry.h"
#include "sdw_entry.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <shadow.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <errno.h>

#define PASSWD_FILENAME "/etc/passwd"
#define SHADOW_FILENAME "/etc/shadow"
#define GROUP_FILENAME "/etc/group"
#define TEMP_PASSWD_FILENAME "/etc/passwd.new"
#define TEMP_SHADOW_FILENAME "/etc/shadow.new"
#define TEMP_GROUP_FILENAME "/etc/group.new"
#define BACKUP_PASSWD_FILENAME "/etc/passwd.backup"
#define BACKUP_SHADOW_FILENAME "/etc/shadow.backup"
#define BACKUP_GROUP_FILENAME "/etc/group.backup"

typedef enum _operation_t {
    EDIT,
    DELETE,
    CREATE
} operation_t;

typedef struct passwd passwd_sys_t;
typedef struct spwd spwd_sys_t;
typedef struct group group_sys_t;

static int32_t iterate_through_db(db_entry_t* p_db_entry,
                                  amxc_var_t* p_update_data,
                                  operation_t op) {
    int32_t retval = -1;
    bool entry_available;
    bool matching_entry_found = false;

    when_failed_trace(db_entry_stream_open(p_db_entry),
                      leave,
                      ERROR,
                      "Failed to open original database stream");
    when_failed_trace(db_entry_entry_get_next(p_db_entry, &entry_available),
                      leave,
                      ERROR,
                      "Failed to open original database entry");
    while(entry_available) {
        bool updating_matching_entry = false;
        if(db_entry_entry_matches(p_db_entry, p_update_data)) {
            matching_entry_found = true;
            updating_matching_entry = true;
            if((op == EDIT) || (op == CREATE)) {
                when_failed_trace(db_entry_entry_update(p_db_entry, p_update_data),
                                  leave,
                                  ERROR,
                                  "Failed to update database entry");
            }
        }
        if(!updating_matching_entry || (op != DELETE)) {
            when_failed_trace(db_entry_entry_put(p_db_entry),
                              leave,
                              ERROR,
                              "Failed to store database entry");
        }
        when_failed_trace(db_entry_entry_get_next(p_db_entry, &entry_available),
                          leave,
                          ERROR,
                          "Failed to open original database entry");
    }
    if(!matching_entry_found && (op == CREATE)) {
        when_failed_trace(db_entry_entry_create_new(p_db_entry, p_update_data),
                          leave,
                          ERROR,
                          "Failed to create a new database entry");
        when_failed_trace(db_entry_entry_put(p_db_entry),
                          leave,
                          ERROR,
                          "Failed to store database entry");
    }
    retval = 0;

leave:
    db_entry_stream_close(p_db_entry);
    return retval;
}

static bool sysconf_contains_gid(gid_t tocheck, gid_list_t gid_list) {
    if(gid_list.list == NULL) {
        return false;
    }
    for(size_t i = 0; i < gid_list.size; i++) {
        if(gid_list.list[i] == tocheck) {
            return true;
        }
    }

    return false;
}

static int32_t copy_file(const char* src_path, const char* dest_path) {
    int32_t retval = -1;
    struct stat file_stats;
    FILE* src_file = NULL;
    FILE* dest_file = NULL;
    size_t bytes_read;
    static uint8_t buf[512];

    src_file = fopen(src_path, "r");
    dest_file = fopen(dest_path, "w");

    if((src_file == NULL) || (dest_file == NULL)) {
        goto leave;
    }

    if(fstat(fileno(src_file), &file_stats) != 0) {
        goto leave;
    }


    while(!feof(src_file)) {
        bytes_read = fread(&buf, sizeof(uint8_t), 512, src_file);
        if(ferror(src_file)) {
            goto leave;
        }
        fwrite(&buf, sizeof(uint8_t), bytes_read, dest_file);
        if(ferror(dest_file)) {
            goto leave;
        }
    }

    retval = 0;

leave:
    if(src_file != NULL) {
        fclose(src_file);
        src_file = NULL;
    }
    if(dest_file != NULL) {
        fclose(dest_file);
        dest_file = NULL;
    }
    return retval;
}

static bool sysconf_grp_memlist_contains_user(const amxc_llist_t* p_member_list,
                                              const userdata_t* p_user_data,
                                              amxc_llist_it_t** pp_found_llist_it) {
    *pp_found_llist_it = NULL;

    amxc_llist_for_each(mit, p_member_list) {
        amxc_var_t* p_member_variant = amxc_var_from_llist_it(mit);
        const char* p_member_string = GET_CHAR(p_member_variant, NULL);
        if(strcmp(p_member_string, p_user_data->username) == 0) {
            *pp_found_llist_it = mit;
            return true;
        }
    }
    return false;
}

static bool sysconf_db_entry_matches_any(const db_entry_t* p_db_entry,
                                         const amxc_llist_t* p_param_list,
                                         amxc_llist_it_t** pp_found_matching_llist_it) {
    *pp_found_matching_llist_it = NULL;
    amxc_llist_for_each(it, p_param_list) {
        amxc_var_t* p_param_var = amxc_var_from_llist_it(it);

        if(db_entry_entry_matches(p_db_entry, p_param_var)) {
            *pp_found_matching_llist_it = it;
            return true;
        }
    }
    return false;
}

static int32_t sysconf_grp_entry_set_memlist(grp_entry_t* p_group_entry,
                                             const amxc_llist_t* p_new_memlist,
                                             amxc_var_t* p_data_skeleton) {
    int32_t retval = -1;
    char* group_name = p_group_entry->mp_grent->gr_name;

    amxc_var_add_key(cstring_t, p_data_skeleton, GROUPNAME_NAME, group_name);
    amxc_var_add_key(amxc_llist_t, p_data_skeleton, GROUPMEMLIST_NAME, p_new_memlist);

    retval = db_entry_entry_update((db_entry_t*) p_group_entry, p_data_skeleton);

    return retval;
}

static int32_t sysconf_update_group_entry(grp_entry_t* p_group_entry,
                                          const userdata_t* p_userdata,
                                          amxc_llist_t* p_skeleton_list) {
    int32_t retval = -1;
    db_entry_t* p_db_entry = (db_entry_t*) p_group_entry;
    amxc_llist_t* p_group_memlist = memlist_to_amxc_llist(p_group_entry->mp_grent->gr_mem);
    amxc_llist_it_t* p_memlist_matching_entry = NULL;
    amxc_llist_it_t* p_skeleton_list_matching_entry = NULL;
    amxc_var_t* p_data_var = NULL;

    bool memlist_contains_user = sysconf_grp_memlist_contains_user(p_group_memlist,
                                                                   p_userdata,
                                                                   &p_memlist_matching_entry);


    bool user_part_of_group = sysconf_db_entry_matches_any(p_db_entry,
                                                           p_skeleton_list,
                                                           &p_skeleton_list_matching_entry);

    if(user_part_of_group && !memlist_contains_user) {
        p_data_var = amxc_var_from_llist_it(p_skeleton_list_matching_entry);
        amxc_llist_it_take(p_skeleton_list_matching_entry);

        amxc_var_t* username_variant;
        amxc_var_new(&username_variant);
        amxc_var_set_type(username_variant, AMXC_VAR_ID_CSTRING);
        amxc_var_set(cstring_t, username_variant, p_userdata->username);

        amxc_llist_append(p_group_memlist, &username_variant->lit);
        if(sysconf_grp_entry_set_memlist(p_group_entry,
                                         p_group_memlist,
                                         p_data_var) != 0) {
            goto leave;
        }
    } else if(!user_part_of_group && memlist_contains_user) {
        amxc_llist_it_take(p_memlist_matching_entry);
        amxc_var_t* member_variant = amxc_var_from_llist_it(p_memlist_matching_entry);
        amxc_var_delete(&member_variant);

        amxc_var_new(&p_data_var);
        amxc_var_set_type(p_data_var, AMXC_VAR_ID_HTABLE);
        amxc_var_add_key(uint32_t,
                         p_data_var,
                         GROUPID_NAME,
                         p_group_entry->mp_grent->gr_gid);

        if(sysconf_grp_entry_set_memlist(p_group_entry,
                                         p_group_memlist,
                                         p_data_var) != 0) {
            goto leave;
        }
    }

    if(db_entry_entry_put(p_db_entry) != 0) {
        goto leave;
    }

    retval = 0;

leave:
    amxc_var_delete(&p_data_var);
    delete_llist_and_contents(&p_group_memlist);
    return retval;
}

static int32_t sysconf_update_user_groups(const userdata_t* p_userdata,
                                          const char* filename) {
    int32_t retval = -1;

    amxc_llist_t* datalist = NULL;
    grp_entry_t* p_group_entry = NULL;
    db_entry_t* p_db_entry = NULL;

    amxc_llist_new(&datalist);

    for(size_t i = 0; i < p_userdata->all_group_ids_list.size; i++) {
        gid_t group_id = p_userdata->all_group_ids_list.list[i];
        amxc_var_t* group_data_variant;
        amxc_var_new(&group_data_variant);
        amxc_var_set_type(group_data_variant, AMXC_VAR_ID_HTABLE);

        amxc_var_add_key(uint32_t, group_data_variant, GROUPID_NAME, group_id);

        amxc_llist_append(datalist, &group_data_variant->lit);
    }

    p_group_entry = grp_entry_new(filename);
    p_db_entry = (db_entry_t*) p_group_entry;

    bool entry_available;

    if(db_entry_stream_open(p_db_entry) != 0) {
        goto leave;
    }
    if(db_entry_entry_get_next(p_db_entry, &entry_available) != 0) {
        goto leave;
    }
    while(entry_available) {

        if(sysconf_update_group_entry(p_group_entry, p_userdata, datalist) != 0) {
            goto leave;
        }

        if(db_entry_entry_get_next(p_db_entry, &entry_available) != 0) {
            goto leave;
        }
    }

    db_entry_stream_close(p_db_entry);

    retval = 0;

leave:
    db_entry_delete(p_db_entry);
    delete_llist_and_contents(&datalist);
    return retval;
}

static int32_t sysconf_check_user_exists(const userdata_t* const user_data,
                                         bool* const exists) {
    int32_t retval = -1;
    *exists = false;
    const struct passwd* pwd_entry = NULL;

    errno = 0;
    setpwent();
    while((pwd_entry = getpwent()) != NULL) {
        errno = 0;
        if(strcmp(pwd_entry->pw_name, user_data->username) == 0) {
            *exists = true;
            retval = 0;
            goto leave;
        }
        if(user_data->user_id == pwd_entry->pw_uid) {
            *exists = true;
            retval = 0;
            goto leave;
        }
    }
    if(errno != 0) {
        goto leave;
    }

    *exists = false;
    retval = 0;

leave:
    endpwent();
    return retval;
}

static int32_t sysconf_check_user_attributes(const userdata_t* const user_data,
                                             bool* const attrs_valid) {
    int32_t retval = -1;
    *attrs_valid = false;
    const struct group* grp_entry;

    if((user_data->shell_path != NULL) && (access(user_data->shell_path, F_OK) != 0)) {
        retval = 0;
        goto leave;
    }

    if(!sysconf_contains_gid(user_data->primary_group_id, user_data->all_group_ids_list)) {
        retval = 0;
        goto leave;
    }

    for(size_t i = 0; i < user_data->all_group_ids_list.size; i++) {
        bool found_group = false;
        setgrent();
        errno = 0;
        while((grp_entry = getgrent()) != NULL) {
            errno = 0;
            if(grp_entry->gr_gid == user_data->all_group_ids_list.list[i]) {
                found_group = true;
                break;
            }
        }
        if(errno != 0) {
            goto leave;
        }
        if(!found_group) {
            retval = 0;
            goto leave;
        }
    }

    *attrs_valid = true;
    retval = 0;

leave:
    endgrent();
    return retval;
}

bool sysconf_check_userdata_new(const userdata_t* const user_data) {
    bool retval = false;
    bool user_exists = false;
    bool user_attrs_valid = true;

    if(sysconf_check_user_exists(user_data, &user_exists) != 0) {
        goto leave;
    }
    if(user_exists) {
        goto leave;
    }

    if(sysconf_check_user_attributes(user_data, &user_attrs_valid) != 0) {
        goto leave;
    }
    if(!user_attrs_valid) {
        goto leave;
    }

    retval = true;

leave:
    return retval;
}

bool sysconf_check_userdata_edit(const userdata_t* const user_data) {
    bool retval = false;
    bool user_exists = false;
    bool user_attrs_valid = true;

    if(sysconf_check_user_exists(user_data, &user_exists) != 0) {
        goto leave;
    }
    if(!user_exists) {
        goto leave;
    }

    if(sysconf_check_user_attributes(user_data, &user_attrs_valid) != 0) {
        goto leave;
    }
    if(!user_attrs_valid) {
        goto leave;
    }

    retval = true;

leave:
    return retval;
}

bool sysconf_check_userdata_del(UNUSED const userdata_t* const user_data) {
    return true; // always allow deletion
}

static bool sysconf_check_userdata(const userdata_t* const user_data, operation_t op) {
    bool retval = false;
    switch(op) {
    case EDIT:
        retval = sysconf_check_userdata_edit(user_data);
        break;
    case CREATE:
        retval = sysconf_check_userdata_new(user_data);
        break;
    case DELETE:
        retval = sysconf_check_userdata_del(user_data);
        break;
    default:
        break;
    }
    return retval;
}

static int32_t sysconf_check_groupdata_exists(const groupdata_t* const group_data,
                                              bool* const exists) {
    int32_t retval = -1;
    *exists = false;
    struct group* grp_entry = NULL;

    errno = 0;
    while((grp_entry = getgrent()) != NULL) {
        errno = 0;
        if(strcmp(grp_entry->gr_name, group_data->groupname) == 0) {
            *exists = false;
            retval = 0;
            goto leave;
        }
        if(grp_entry->gr_gid == group_data->group_id) {
            *exists = false;
            retval = 0;
            goto leave;
        }
    }
    if(errno != 0) {
        goto leave;
    }
    *exists = false;
    retval = 0;

leave:
    endgrent();
    return retval;
}

bool sysconf_check_groupdata_new(const groupdata_t* const group_data) {
    bool retval = false;
    bool group_exists = false;

    if(sysconf_check_groupdata_exists(group_data, &group_exists) != 0) {
        goto leave;
    }

    retval = !group_exists; // Add is allowed if group does not exist

leave:
    return retval;
}

bool sysconf_check_groupdata_edit(const groupdata_t* const group_data) {
    bool retval = false;
    bool group_exists = true;

    if(sysconf_check_groupdata_exists(group_data, &group_exists) != 0) {
        goto leave;
    }

    retval = group_exists; // Edit is allowed if group exists

leave:
    return retval;
}

bool sysconf_check_groupdata_del(const groupdata_t* const group_to_delete) {
    bool ok_to_delete = false;
    struct passwd* pwd_entry = NULL;

    setpwent();
    errno = 0;
    while((pwd_entry = getpwent()) != NULL) {
        errno = 0;
        if(pwd_entry->pw_gid == group_to_delete->group_id) {
            goto leave;
        }
    }
    if(errno != 0) {
        goto leave;
    }

    ok_to_delete = true;

leave:
    endpwent();
    return ok_to_delete;
}

static bool sysconf_check_groupdata(const groupdata_t* const group_data, operation_t op) {
    bool retval = false;
    switch(op) {
    case EDIT:
        retval = sysconf_check_groupdata_edit(group_data);
        break;
    case CREATE:
        retval = sysconf_check_groupdata_new(group_data);
        break;
    case DELETE:
        retval = sysconf_check_groupdata_del(group_data);
        break;
    default:
        break;
    }
    return retval;
}

static int32_t sysconf_user_file_transaction(void) {
    int32_t retval = -1;
    int32_t success = 0;
    bool dirty = false;

    success |= copy_file(PASSWD_FILENAME, BACKUP_PASSWD_FILENAME);
    success |= copy_file(SHADOW_FILENAME, BACKUP_SHADOW_FILENAME);
    success |= copy_file(GROUP_FILENAME, BACKUP_GROUP_FILENAME);
    if(success != 0) {
        goto leave;
    }
    dirty = true;
    success |= remove(PASSWD_FILENAME);
    success |= rename(TEMP_PASSWD_FILENAME, PASSWD_FILENAME);
    success |= remove(SHADOW_FILENAME);
    success |= rename(TEMP_SHADOW_FILENAME, SHADOW_FILENAME);
    success |= remove(GROUP_FILENAME);
    success |= rename(TEMP_GROUP_FILENAME, GROUP_FILENAME);
    if(success != 0) {
        goto leave;
    }
    dirty = false;
    remove(BACKUP_PASSWD_FILENAME);
    remove(BACKUP_SHADOW_FILENAME);
    remove(BACKUP_GROUP_FILENAME);

    retval = 0;

leave:
    if(dirty) {
        remove(PASSWD_FILENAME);
        rename(BACKUP_PASSWD_FILENAME, PASSWD_FILENAME);
        remove(SHADOW_FILENAME);
        rename(BACKUP_SHADOW_FILENAME, SHADOW_FILENAME);
        remove(GROUP_FILENAME);
        rename(BACKUP_GROUP_FILENAME, GROUP_FILENAME);

        remove(BACKUP_PASSWD_FILENAME);
        remove(BACKUP_SHADOW_FILENAME);
        remove(BACKUP_GROUP_FILENAME);
    }
    return retval;
}


static int32_t sysconf_action_user(const userdata_t* const user, operation_t op) {
    int32_t retval = -1;
    bool files_locked = false;
    amxc_var_t* passwd_data_var = NULL;
    amxc_var_t* shadow_data_var = NULL;
    pwd_entry_t* pwd_entry = NULL;
    sdw_entry_t* shadow_entry = NULL;

    if(!sysconf_check_userdata(user, op)) {
        goto leave;
    }

    amxc_var_new(&passwd_data_var);
    amxc_var_set_type(passwd_data_var, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(uint32_t, passwd_data_var, USERID_NAME, user->user_id);
    amxc_var_add_key(cstring_t, passwd_data_var, USERNAME_NAME, user->username);
    amxc_var_add_key(uint32_t, passwd_data_var, USERGROUPID_NAME, user->primary_group_id);
    amxc_var_add_key(cstring_t, passwd_data_var, USERSHELL_NAME, user->shell_path);

    pwd_entry = pwd_entry_new(TEMP_PASSWD_FILENAME);
    if(iterate_through_db((db_entry_t*) pwd_entry, passwd_data_var, op) != 0) {
        goto leave;
    }
    db_entry_delete((db_entry_t*) pwd_entry);
    pwd_entry = NULL;

    amxc_var_new(&shadow_data_var);
    amxc_var_set_type(shadow_data_var, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, shadow_data_var, SHADOWNAME_NAME, user->username);
    amxc_var_add_key(cstring_t, shadow_data_var, SHADOWPASSWD_NAME, user->password);

    shadow_entry = sdw_entry_new(TEMP_SHADOW_FILENAME);
    if(iterate_through_db((db_entry_t*) shadow_entry, shadow_data_var, op) != 0) {
        goto leave;
    }
    db_entry_delete((db_entry_t*) shadow_entry);
    shadow_entry = NULL;

    if(lckpwdf() != 0) {
        goto leave;
    }
    files_locked = true;

    if(sysconf_update_user_groups(user, TEMP_GROUP_FILENAME) != 0) {
        goto leave;
    }

    if(sysconf_user_file_transaction() != 0) {
        goto leave;
    }

    retval = 0;

leave:
    amxc_var_delete(&passwd_data_var);
    amxc_var_delete(&shadow_data_var);
    if(pwd_entry != NULL) {
        db_entry_delete((db_entry_t*) pwd_entry);
        pwd_entry = NULL;
    }
    if(shadow_entry != NULL) {
        db_entry_delete((db_entry_t*) shadow_entry);
        shadow_entry = NULL;
    }
    if(files_locked) {
        ulckpwdf();
    }
    return retval;
}

int32_t sysconf_add_user(const userdata_t* const user) {
    return sysconf_action_user(user, CREATE);
}

int32_t sysconf_edit_user(const userdata_t* const user) {
    return sysconf_action_user(user, EDIT);
}

int32_t sysconf_del_user(const userdata_t* const user_to_delete) {
    userdata_t emptied_user = *user_to_delete;

    emptied_user.all_group_ids_list.size = 0;
    emptied_user.all_group_ids_list.list = NULL;
    return sysconf_action_user(&emptied_user, DELETE);
}

static int32_t sysconf_group_file_transaction(void) {
    int32_t retval = -1;
    int32_t success = 0;
    bool dirty = false;

    if(copy_file(GROUP_FILENAME, BACKUP_GROUP_FILENAME) != 0) {
        goto leave;
    }

    dirty = true;
    success |= remove(GROUP_FILENAME);
    success |= rename(TEMP_GROUP_FILENAME, GROUP_FILENAME);
    if(success != 0) {
        goto leave;
    }
    dirty = false;

    remove(BACKUP_GROUP_FILENAME);

    retval = 0;

leave:
    if(dirty) {
        remove(GROUP_FILENAME);
        rename(BACKUP_GROUP_FILENAME, GROUP_FILENAME);
    }
    return retval;
}

static int32_t sysconf_action_group(const groupdata_t* const group, operation_t op) {
    int32_t retval = -1;
    amxc_var_t* data_variant;
    grp_entry_t* group_entry = NULL;

    if(!sysconf_check_groupdata(group, op)) {
        goto leave;
    }

    amxc_var_new(&data_variant);
    amxc_var_set_type(data_variant, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(uint32_t, data_variant, GROUPID_NAME, group->group_id);
    amxc_var_add_key(cstring_t, data_variant, GROUPNAME_NAME, group->groupname);

    group_entry = grp_entry_new(TEMP_GROUP_FILENAME);

    if(iterate_through_db((db_entry_t*) group_entry, data_variant, op) != 0) {
        goto leave;
    }

    if(sysconf_group_file_transaction() != 0) {
        goto leave;
    }

    retval = 0;

leave:
    amxc_var_delete(&data_variant);
    data_variant = NULL;
    db_entry_delete((db_entry_t*) group_entry);
    group_entry = NULL;
    return retval;
}

int32_t sysconf_add_group(const groupdata_t* const group) {
    return sysconf_action_group(group, CREATE);
}

int32_t sysconf_edit_group(const groupdata_t* const group) {
    return sysconf_action_group(group, EDIT);
}

int32_t sysconf_del_group(const groupdata_t* const group_to_delete) {
    return sysconf_action_group(group_to_delete, DELETE);
}
