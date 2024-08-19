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
#include "usermanagement_util.h"

#include "usermanagement.h"
#include "dm_usermanagement.h"

#include <stdio.h>
#include <string.h>

#include <amxd/amxd_object.h>
#include <amxc/amxc_llist.h>

#define DM_HASHEDPASSWD_NAME "HashedPassword"
#define DM_HOME_DIRECTORY_NAME "HomeDirectory"

typedef struct _parameter_handler {
    const char* parameter_name;
    amxc_llist_it_t ll_it;
} parameter_handler_t;

typedef struct _path {
    const char* path;
    amxc_llist_it_t ll_it;
} path_t;

char* _hashed_password_path = NULL;
char* _home_directory_path = NULL;

amxc_llist_t* _shared_paths = NULL;
amxc_llist_t* _forbidden_paths = NULL;
amxc_llist_t* _parameters_with_dedicated_handler = NULL;

const cstring_t get_home_directory_path(void) {

    if(_home_directory_path == NULL) {
        amxc_string_t home_directory;
        amxc_string_init(&home_directory, 0);
        amxc_string_setf(&home_directory, "%s" DM_HOME_DIRECTORY_NAME, usermanagement_get_prefix());
        _home_directory_path = amxc_string_take_buffer(&home_directory);
        amxc_string_clean(&home_directory);
    }
    return _home_directory_path;
}

const cstring_t get_hashed_password_path(void) {
    if(_hashed_password_path == NULL) {
        amxc_string_t hashed_password;
        amxc_string_init(&hashed_password, 0);
        amxc_string_setf(&hashed_password, "%s" DM_HASHEDPASSWD_NAME, usermanagement_get_prefix());
        _hashed_password_path = amxc_string_take_buffer(&hashed_password);
        amxc_string_clean(&hashed_password);
    }
    return _hashed_password_path;
}

void delete_variant_from_llist_it(amxc_llist_it_t* it) {
    amxc_var_t* variant = amxc_var_from_llist_it(it);
    amxc_var_delete(&variant);
}

static void parameter_handler_delete(amxc_llist_it_t* lit) {
    parameter_handler_t* d = NULL;

    when_null(lit, exit);
    d = amxc_container_of(lit, parameter_handler_t, ll_it);
    free(d);
exit:
    return;
}

static void parameter_handler_add(amxc_llist_t* list, const char* parameter_name) {
    parameter_handler_t* d = NULL;

    when_null(list, exit);
    d = (parameter_handler_t*) calloc(1, sizeof(parameter_handler_t));
    when_null(d, exit);
    d->parameter_name = parameter_name;
    when_failed(amxc_llist_append(list, &d->ll_it), failed);
exit:
    return;
failed:
    free(d);
    return;
}

bool check_if_parameters_have_dedicated_handler(const amxc_htable_t* p_parameters) {

    bool has_dedicated_handler = false;
    size_t count = 0;
    when_null(p_parameters, exit);

    if(_parameters_with_dedicated_handler == NULL) {
        amxc_llist_new(&_parameters_with_dedicated_handler);
        amxc_llist_init(_parameters_with_dedicated_handler);
        parameter_handler_add(_parameters_with_dedicated_handler, DM_USERNAME);
        parameter_handler_add(_parameters_with_dedicated_handler, DM_USERID);
        parameter_handler_add(_parameters_with_dedicated_handler, DM_ENABLE_NAME);
        parameter_handler_add(_parameters_with_dedicated_handler, DM_GROUP_PARTICIPATION_NAME);
        parameter_handler_add(_parameters_with_dedicated_handler, DM_ROLE_PARTICIPATION_NAME);
        parameter_handler_add(_parameters_with_dedicated_handler, DM_SHELL_NAME);
        parameter_handler_add(_parameters_with_dedicated_handler, get_home_directory_path());
    }

    amxc_llist_for_each(lit, _parameters_with_dedicated_handler) {
        parameter_handler_t* d = amxc_container_of(lit, parameter_handler_t, ll_it);
        if(amxc_htable_contains(p_parameters, d->parameter_name)) {
            count++;
        }
    }

    has_dedicated_handler = (amxc_htable_size(p_parameters) == count);
exit:
    return has_dedicated_handler;
}

static void llist_path_delete(amxc_llist_it_t* lit) {
    path_t* d = NULL;

    when_null(lit, exit);
    d = amxc_container_of(lit, path_t, ll_it);
    free(d);
exit:
    return;
}

static void llist_path_add(amxc_llist_t* list, const char* path) {
    path_t* d = NULL;

    when_null(list, exit);
    d = (path_t*) calloc(1, sizeof(path_t));
    when_null(d, exit);
    d->path = path;
    when_failed(amxc_llist_append(list, &d->ll_it), failed);
exit:
    return;
failed:
    free(d);
    return;
}

bool is_shared_path(const char* path) {
    bool is_shared_path = false;

    when_null(path, exit);

    if(_shared_paths == NULL) {
        amxc_llist_new(&_shared_paths);
        amxc_llist_init(_shared_paths);
        llist_path_add(_shared_paths, "/var");
        llist_path_add(_shared_paths, "/var/");
        llist_path_add(_shared_paths, "/tmp");
        llist_path_add(_shared_paths, "/tmp/");
    }

    amxc_llist_for_each(lit, _shared_paths) {
        path_t* d = amxc_container_of(lit, path_t, ll_it);
        if(strcmp(path, d->path) == 0) {
            is_shared_path = true;
            break;
        }
    }

exit:
    return is_shared_path;
}

bool is_forbidden_path(const char* path) {
    bool is_forbidden_path = false;

    when_null(path, exit);

    if(_forbidden_paths == NULL) {
        amxc_llist_new(&_forbidden_paths);
        amxc_llist_init(_forbidden_paths);
        llist_path_add(_forbidden_paths, "/");
        llist_path_add(_forbidden_paths, "/home");
        llist_path_add(_forbidden_paths, "/home/");
    }

    amxc_llist_for_each(lit, _forbidden_paths) {
        path_t* d = amxc_container_of(lit, path_t, ll_it);
        if(strcmp(path, d->path) == 0) {
            is_forbidden_path = true;
            break;
        }
    }

exit:
    return is_forbidden_path;
}


void utils_init(void) {
    // Nothing to do here
}

void utils_cleanup(void) {
    free(_hashed_password_path);
    _hashed_password_path = NULL;
    free(_home_directory_path);
    _home_directory_path = NULL;

    amxc_llist_delete(&_parameters_with_dedicated_handler, parameter_handler_delete);
    amxc_llist_delete(&_shared_paths, llist_path_delete);
    amxc_llist_delete(&_forbidden_paths, llist_path_delete);
}
