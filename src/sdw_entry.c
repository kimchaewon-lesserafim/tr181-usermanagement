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
#include "sdw_entry.h"

#include <stdlib.h>
#include <errno.h>
#include <string.h>

#include <debug/user_trace.h>

#include "passwd_hash_algo_prefix.h"

#define SECONDS_PER_DAY (60L * 60L * 24L);
#define MIN_DAYS_BEFORE_CHANGE 0
#define MAX_DAYS_BEFORE_CHANGE 99999
#define DAYS_BEFORE_WARN 7
#define DAYS_BEFORE_INACTIVE -1
#define DAYS_BEFORE_DISABLE -1
#define RESERVED -1

#define PASSWD_INVALID_STR "\x7f"

static void sdw_entry_set_spent(sdw_entry_t* p_this,
                                shadow_sys_t* new_spent,
                                bool should_be_freed) {
    SAH_TRACE_IN();
    when_null_trace(p_this, exit, ERROR, "No shadow database entry found");
    if(p_this->m_free_spent && (p_this->mp_spent != NULL)) {
        free(p_this->mp_spent->sp_namp);
        free(p_this->mp_spent->sp_pwdp);
        free(p_this->mp_spent);
    }
    p_this->mp_spent = new_spent;
    p_this->m_free_spent = should_be_freed;
exit:
    SAH_TRACE_OUT();
}

static int32_t sdw_entry_entry_get_next(db_entry_t* p_this, bool* p_entry_found) {
    SAH_TRACE_IN();
    sdw_entry_t* sdw_entry = (sdw_entry_t*) p_this;

    when_null_trace(p_entry_found, exit, ERROR, "No boolean variable provided");
    *p_entry_found = false;
    when_null_trace(sdw_entry, exit, ERROR, "No shadow database entry found");

    sdw_entry_set_spent(sdw_entry, fgetspent(sdw_entry->mp_shadow_file), false);

    if(sdw_entry->mp_spent != NULL) {
        *p_entry_found = true;
    }

exit:
    SAH_TRACE_OUT();
    return 0;
}

static int32_t sdw_entry_entry_put(db_entry_t* p_this) {
    SAH_TRACE_IN();
    int32_t retval = -1;
    sdw_entry_t* sdw_entry = (sdw_entry_t*) p_this;

    when_null_trace(sdw_entry, exit, ERROR, "No shadow database entry found");
    when_failed_trace(putspent(sdw_entry->mp_spent, sdw_entry->m_db_entry.mp_output_file),
                      exit,
                      ERROR,
                      "Failed to store shadow database entry: %s",
                      strerror(errno));
    retval = 0;
exit:
    SAH_TRACE_OUT();
    return retval;
}

static bool sdw_entry_entry_matches(const db_entry_t* p_this,
                                    const amxc_var_t* p_data) {
    SAH_TRACE_IN();
    bool rv = false;
    sdw_entry_t* sdw_entry = (sdw_entry_t*) p_this;
    const char* const username = GET_CHAR(p_data, SHADOWNAME_NAME);

    when_null_trace(sdw_entry, exit, ERROR, "No shadow database entry found");
    when_null_trace(sdw_entry->mp_spent, exit, ERROR, "No shadow structure found");
    when_null_trace(sdw_entry->mp_spent->sp_namp, exit, ERROR, "No login name found");
    if((username != NULL) && (strcmp(sdw_entry->mp_spent->sp_namp, username) == 0)) {
        rv = true;
    }

exit:
    SAH_TRACE_OUT();
    return rv;
}

static void sdw_entry_set_default_shadow_values(shadow_sys_t* to_fill) {
    when_null_trace(to_fill, exit, ERROR, "No shadow structure found");
    to_fill->sp_lstchg = time(NULL) / SECONDS_PER_DAY;
    to_fill->sp_min = MIN_DAYS_BEFORE_CHANGE;
    to_fill->sp_max = MAX_DAYS_BEFORE_CHANGE;
    to_fill->sp_warn = DAYS_BEFORE_WARN;
    to_fill->sp_inact = DAYS_BEFORE_INACTIVE;
    to_fill->sp_expire = DAYS_BEFORE_DISABLE;
    to_fill->sp_flag = RESERVED;
exit:
    return;
}

/**
 * Generate a password hash suited for the /etc/shadow file
 *
 * If no valid password is given we default to an invalid hash (e.g. "*" or "!").
 * Invalid hashes are used to lock/block the user's password.
 *
 * @param username The username of the corresponding hash (used for logging only)
 * @param password The password that has to be hashed
 *
 * @return a char array containing the hash. Has to be freed
 **/
static char* generate_password_hash(const char* const username, const char* const password) {
    (void) username;
    const char* hash = NULL;
    when_str_empty_status(password, exit, hash = "");
    when_true(strcmp(password, PASSWD_INVALID_STR) == 0, exit);

    errno = 0;
    hash = crypt(password, "$" PASSWORD_HASH_ALGO_STR "$ab");
    when_null_trace(hash, exit, ERROR, "Failed (%d) to hash password of %s. Locking password!", errno, username);
exit:
    if(hash == NULL) {
        hash = "*";
    }
    return strdup(hash);
}

static int32_t sdw_entry_entry_update(db_entry_t* p_this,
                                      const amxc_var_t* p_data) {
    SAH_TRACE_IN();
    sdw_entry_t* sdw_entry = (sdw_entry_t*) p_this;
    shadow_sys_t* new_entry = NULL;
    const char* const username = GET_CHAR(p_data, SHADOWNAME_NAME);
    const char* const password = GET_CHAR(p_data, SHADOWPASSWD_NAME);

    when_null_trace(sdw_entry, exit, ERROR, "No shadow database entry found");
    new_entry = (shadow_sys_t*) calloc(1, sizeof(shadow_sys_t));
    when_null_trace(new_entry, exit, ERROR, "Failed to allocate new shadow entry");

    USER_TRACE_WARNING(TRACE_CAT_SYSTEM, "Password of user %s has changed!", username);

    sdw_entry_set_default_shadow_values(new_entry);
    new_entry->sp_namp = strdup(username);
    new_entry->sp_pwdp = generate_password_hash(username, password);

    sdw_entry_set_spent(sdw_entry, new_entry, true);
exit:
    SAH_TRACE_OUT();
    return 0;
}

static int32_t sdw_entry_entry_create_new(db_entry_t* p_this,
                                          const amxc_var_t* p_data) {
    SAH_TRACE_IN();
    sdw_entry_t* sdw_entry = (sdw_entry_t*) p_this;
    shadow_sys_t* new_entry = NULL;
    const char* const username = GET_CHAR(p_data, SHADOWNAME_NAME);
    const char* const password = GET_CHAR(p_data, SHADOWPASSWD_NAME);

    when_null_trace(sdw_entry, exit, ERROR, "No shadow database entry found");
    new_entry = (shadow_sys_t*) calloc(1, sizeof(shadow_sys_t));
    when_null_trace(new_entry, exit, ERROR, "Failed to allocate new shadow entry");

    sdw_entry_set_default_shadow_values(new_entry);
    new_entry->sp_namp = strdup(username);
    new_entry->sp_pwdp = generate_password_hash(username, password);

    sdw_entry_set_spent(sdw_entry, new_entry, true);
exit:
    SAH_TRACE_OUT();
    return 0;
}

static int32_t sdw_entry_stream_open(db_entry_t* p_this) {
    SAH_TRACE_IN();
    int rv = -1;
    sdw_entry_t* p_sdw_entry = (sdw_entry_t*) p_this;

    when_null_trace(p_sdw_entry, exit, ERROR, "No shadow database entry found");

    when_not_null_status(p_sdw_entry->mp_shadow_file, exit, rv = 0);

    p_sdw_entry->mp_shadow_file = fopen(SHADOW_FILENAME, "r");
    fseek(p_sdw_entry->mp_shadow_file, 0, SEEK_SET);

    when_null_trace(p_sdw_entry->mp_shadow_file, exit, ERROR, "Failed to open shadow file stream: %s", strerror(errno));
    rv = 0;

exit:
    SAH_TRACE_OUT();
    return rv;
}

static int32_t sdw_entry_stream_close(db_entry_t* p_this) {
    SAH_TRACE_IN();
    int rv = -1;
    sdw_entry_t* p_sdw_entry = (sdw_entry_t*) p_this;

    when_null_trace(p_sdw_entry, exit, ERROR, "No shadow database entry found");
    when_null_status(p_sdw_entry->mp_shadow_file, exit, rv = 0);

    fflush(p_sdw_entry->mp_shadow_file);
    fclose(p_sdw_entry->mp_shadow_file);
    p_sdw_entry->mp_shadow_file = NULL;

    rv = 0;

exit:
    SAH_TRACE_OUT();
    return rv;
}

static int32_t sdw_entry_stream_reset(UNUSED db_entry_t* p_this) {
    SAH_TRACE_IN();
    int rv = -1;
    sdw_entry_t* p_sdw_entry = (sdw_entry_t*) p_this;

    when_null_trace(p_sdw_entry, exit, ERROR, "No shadow database entry found");
    when_null_status(p_sdw_entry->mp_shadow_file, exit, rv = 0);

    fseek(p_sdw_entry->mp_shadow_file, 0, SEEK_SET);
    rv = 0;

exit:
    SAH_TRACE_OUT();
    return rv;
}

static void sdw_entry_clean(db_entry_t* p_this) {
    SAH_TRACE_IN();
    sdw_entry_t* sdw_entry = (sdw_entry_t*) p_this;

    when_null_trace(sdw_entry, exit, ERROR, "No shadow database entry found");

    db_entry_clean(p_this);

    sdw_entry_stream_close(p_this);
    sdw_entry_set_spent(sdw_entry, NULL, false);

    ulckpwdf();
exit:
    SAH_TRACE_OUT();
}

static const vtable_t sdw_vtable = {
    .entry_get_next = &sdw_entry_entry_get_next,
    .entry_put = &sdw_entry_entry_put,
    .entry_matches = &sdw_entry_entry_matches,
    .entry_update = &sdw_entry_entry_update,
    .entry_create = &sdw_entry_entry_create_new,
    .stream_open = &sdw_entry_stream_open,
    .stream_close = &sdw_entry_stream_close,
    .stream_reset = &sdw_entry_stream_reset,
    .clean = &sdw_entry_clean
};

static int32_t sdw_entry_init(sdw_entry_t* p_this, const char* const p_filename) {
    SAH_TRACE_IN();
    int32_t retval = -1;

    when_null_trace(p_this, exit, ERROR, "No shadow database entry found");
    when_failed_trace(db_entry_init((db_entry_t*) p_this, p_filename),
                      exit,
                      ERROR,
                      "Failed to initialize database entry");

    lckpwdf();

    p_this->mp_spent = NULL;
    p_this->mp_shadow_file = NULL;
    p_this->m_db_entry.mp_vtable = &sdw_vtable;

    retval = 0;

exit:
    SAH_TRACE_OUT();
    return retval;
}

sdw_entry_t* sdw_entry_new(const char* const p_filename) {
    SAH_TRACE_IN();
    sdw_entry_t* new_entry = (sdw_entry_t*) calloc(1, sizeof(sdw_entry_t));
    when_null_oom(new_entry, exit, "new_entry");

    if(sdw_entry_init(new_entry, p_filename) != 0) {
        free(new_entry);
        new_entry = NULL;
        SAH_TRACEZ_ERROR(ME, "Failed to initialize new shadow entry");
        goto exit;
    }

exit:
    SAH_TRACE_OUT();
    return new_entry;
}
