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

#include "pwd_entry.h"

#include <stdlib.h>
#include <grp.h>
#include <errno.h>
#include <string.h>
#include <shadow.h>

#define DEFAULT_HOMEDIR "/var"
#define DEFAULT_SHELL "/bin/false"


static void pwd_entry_set_pwent(pwd_entry_t* p_this,
                                passwd_sys_t* newpwent,
                                bool should_be_freed) {
    if(p_this->m_free_pwent && (p_this->mp_pwent != NULL)) {
        free(p_this->mp_pwent->pw_name);
        free(p_this->mp_pwent->pw_gecos);
        free(p_this->mp_pwent->pw_passwd);
        free(p_this->mp_pwent->pw_dir);
        free(p_this->mp_pwent->pw_shell);
        free(p_this->mp_pwent);
    }
    p_this->mp_pwent = newpwent;
    p_this->m_free_pwent = should_be_freed;
}

static int32_t pwd_entry_entry_get_next(db_entry_t* p_this, bool* p_entry_found) {
    pwd_entry_t* pwd_entry = (pwd_entry_t*) p_this;

    *p_entry_found = false;
    errno = 0;
    pwd_entry_set_pwent(pwd_entry, getpwent(), false);
    if((pwd_entry->mp_pwent == NULL) && (errno != 0)) {
        return -1;
    }
    if(pwd_entry->mp_pwent != NULL) {
        *p_entry_found = true;
    }
    return 0;
}

static int32_t pwd_entry_entry_put(db_entry_t* p_this) {
    pwd_entry_t* pwd_entry = (pwd_entry_t*) p_this;

    return putpwent(pwd_entry->mp_pwent, pwd_entry->m_db_entry.mp_output_file);
}

static bool pwd_entry_entry_matches(const db_entry_t* p_this, const amxc_var_t* p_data) {
    pwd_entry_t* pwd_entry = (pwd_entry_t*) p_this;

    uint32_t user_id = GET_UINT32(p_data, USERID_NAME);
    const char* const user_name = GET_CHAR(p_data, USERNAME_NAME);

    if(pwd_entry->mp_pwent->pw_uid == user_id) {
        return true;
    }
    if((user_name != NULL) && (strcmp(pwd_entry->mp_pwent->pw_name, user_name) == 0)) {
        return true;
    }
    return false;
}

static int32_t pwd_entry_entry_update(db_entry_t* p_this, const amxc_var_t* p_data) {
    pwd_entry_t* pwd_entry = (pwd_entry_t*) p_this;
    passwd_sys_t* new_pwent = (passwd_sys_t*) calloc(1, sizeof(passwd_sys_t));

    uint32_t user_id = GET_UINT32(p_data, USERID_NAME);
    bool data_contains_grp = amxc_var_get_key(p_data,
                                              USERGROUPID_NAME,
                                              AMXC_VAR_FLAG_DEFAULT) != NULL;
    uint32_t group_id = GET_UINT32(p_data, USERGROUPID_NAME);
    const char* const user_name = GET_CHAR(p_data, USERNAME_NAME);
    const char* const home_dir = GET_CHAR(p_data, USERHOMEDIR_NAME);
    const char* const shell = GET_CHAR(p_data, USERSHELL_NAME);

    new_pwent->pw_uid = user_id;
    new_pwent->pw_name = strdup(user_name);
    new_pwent->pw_gecos = strdup(user_name);
    new_pwent->pw_passwd = strdup("x");

    if(home_dir != NULL) {
        new_pwent->pw_dir = strdup(home_dir);
    } else {
        new_pwent->pw_dir = strdup(pwd_entry->mp_pwent->pw_dir);
    }

    if(data_contains_grp) {
        new_pwent->pw_gid = group_id; // bad
    } else {
        new_pwent->pw_gid = pwd_entry->mp_pwent->pw_gid;
    }

    if(shell != NULL) {
        new_pwent->pw_shell = strdup(shell);
    } else {
        new_pwent->pw_shell = strdup(pwd_entry->mp_pwent->pw_shell);
    }

    pwd_entry_set_pwent(pwd_entry, new_pwent, true);

    return 0;
}

static int32_t pwd_entry_entry_create_new(db_entry_t* p_this, const amxc_var_t* p_data) {
    pwd_entry_t* pwd_entry = (pwd_entry_t*) p_this;
    passwd_sys_t* new_pwent = (passwd_sys_t*) calloc(1, sizeof(passwd_sys_t));

    uint32_t user_id = GET_UINT32(p_data, USERID_NAME);
    uint32_t group_id = GET_UINT32(p_data, USERGROUPID_NAME);
    const char* const user_name = GET_CHAR(p_data, USERNAME_NAME);
    const char* const home_dir = GET_CHAR(p_data, USERHOMEDIR_NAME);
    const char* const shell = GET_CHAR(p_data, USERSHELL_NAME);

    new_pwent->pw_uid = user_id;
    new_pwent->pw_name = strdup(user_name);
    new_pwent->pw_gecos = strdup(user_name);
    new_pwent->pw_gid = group_id;
    new_pwent->pw_passwd = strdup("x");

    if(home_dir != NULL) {
        new_pwent->pw_dir = strdup(home_dir);
    } else {
        new_pwent->pw_dir = strdup(DEFAULT_HOMEDIR);
    }

    if(shell != NULL) {
        new_pwent->pw_shell = strdup(shell);
    } else {
        new_pwent->pw_shell = strdup(DEFAULT_SHELL);
    }

    pwd_entry_set_pwent(pwd_entry, new_pwent, true);

    return 0;
}

static int32_t pwd_entry_stream_open(UNUSED db_entry_t* p_this) {
    errno = 0;
    setpwent();
    if(errno != 0) {
        return -1;
    }
    return 0;
}

static int32_t pwd_entry_stream_close(UNUSED db_entry_t* p_this) {
    errno = 0;
    endpwent();
    if(errno != 0) {
        return -1;
    }
    return 0;
}

static int32_t pwd_entry_stream_reset(UNUSED db_entry_t* p_this) {
    errno = 0;
    setpwent();
    if(errno != 0) {
        return -1;
    }
    return 0;
}

static void pwd_entry_clean(db_entry_t* p_this) {
    pwd_entry_t* pwd_entry = (pwd_entry_t*) p_this;

    db_entry_clean(p_this);

    pwd_entry_set_pwent(pwd_entry, NULL, false);

    ulckpwdf();
}

static void pwd_entry_delete(db_entry_t* p_this) {
    pwd_entry_clean(p_this);
    free(p_this);
}

static const vtable_t pwd_vtable = {
    .entry_get_next = &pwd_entry_entry_get_next,
    .entry_put = &pwd_entry_entry_put,
    .entry_matches = &pwd_entry_entry_matches,
    .entry_update = &pwd_entry_entry_update,
    .entry_create = &pwd_entry_entry_create_new,
    .stream_open = &pwd_entry_stream_open,
    .stream_close = &pwd_entry_stream_close,
    .stream_reset = &pwd_entry_stream_reset,
    .del = &pwd_entry_delete
};

static int32_t pwd_entry_init(pwd_entry_t* p_this, const char* const p_filename) {
    db_entry_init((db_entry_t*) p_this, p_filename);

    lckpwdf();

    p_this->mp_pwent = NULL;
    p_this->m_free_pwent = false;

    p_this->m_db_entry.mp_vtable = &pwd_vtable;

    return 0;
}

pwd_entry_t* pwd_entry_new(const char* const p_filename) {
    pwd_entry_t* new_entry = (pwd_entry_t*) calloc(1, sizeof(pwd_entry_t));

    pwd_entry_init(new_entry, p_filename);

    return new_entry;
}
