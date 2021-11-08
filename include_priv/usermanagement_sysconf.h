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
#ifndef __USERMANAGEMENT_SYSCONF__
#define __USERMANAGEMENT_SYSCONF__

#ifdef __cplusplus
extern "C" {
#endif

#include "usermanagement.h"

#include <stdint.h>
#include <stdbool.h>
#include <pwd.h>
#include <grp.h>

typedef struct _gid_list_t {
    gid_t* list;
    size_t size;
} gid_list_t;

typedef struct _userdata_t {
    const char* username;
    const char* password;
    uid_t user_id;
    gid_t primary_group_id;
    gid_list_t all_group_ids_list;
    const char* shell_path;
} userdata_t;

typedef struct _groupdata_t {
    const char* groupname;
    gid_t group_id;
} groupdata_t;


bool sysconf_check_userdata_new(const userdata_t* const user_to_check);
bool sysconf_check_userdata_edit(const userdata_t* const user_to_check);
bool sysconf_check_userdata_del(const userdata_t* const user_to_check);

bool sysconf_check_groupdata_new(const groupdata_t* const group_to_check);
bool sysconf_check_groupdata_edit(const groupdata_t* const group_to_check);
bool sysconf_check_groupdata_del(const groupdata_t* const group_to_check);

int32_t sysconf_add_user(const userdata_t* const user_to_add);
int32_t sysconf_edit_user(const userdata_t* const user_to_edit);
int32_t sysconf_del_user(const userdata_t* const user_to_delete);

int32_t sysconf_add_group(const groupdata_t* const group_to_add);
int32_t sysconf_edit_group(const groupdata_t* const group_to_edit);
int32_t sysconf_del_group(const groupdata_t* const group_to_delete);

// const char* sysconf_get_error_message(void); // change to sahtrace

#ifdef __cplusplus
}
#endif

#endif // __USERMANAGEMENT_SYSCONF__