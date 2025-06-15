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

#include <stdarg.h>
#include <setjmp.h>
#include <stdlib.h>
#include <cmocka.h>

#include "resolver.h"

#include "usermanagement_rpc_calls.h"
#include "dm_usermanagement.h"


#define resolver_add_function(parser, func_name) assert_int_equal(amxo_resolver_ftab_add(parser, #func_name, AMXO_FUNC(_ ## func_name)), 0);

void resolver_add_all_functions(amxo_parser_t* parser) {
    // Common
    resolver_add_function(parser, add_instance);
    resolver_add_function(parser, delete_instance_if_false);
    resolver_add_function(parser, check_uniq);

    // Users.
    resolver_add_function(parser, CheckCredentialsDiagnostics);
    resolver_add_function(parser, CreateNewUser);

    // Users.Group
    resolver_add_function(parser, sync_group_to_system);
    resolver_add_function(parser, edit_group_name_on_system);
    resolver_add_function(parser, edit_group_id_on_system);
    resolver_add_function(parser, edit_group_role_participation_on_system);
    resolver_add_function(parser, del_group_from_system);

    // Users.User
    resolver_add_function(parser, sync_user_to_system);
    resolver_add_function(parser, edit_user_name_on_system);
    resolver_add_function(parser, edit_user_id_on_system);
    resolver_add_function(parser, edit_user_password_on_system);
    resolver_add_function(parser, edit_user_role_participation_on_system);
    resolver_add_function(parser, edit_user_group_participation_on_system);
    resolver_add_function(parser, edit_user_home_directory_on_system);
    resolver_add_function(parser, edit_user_shell_on_system);
    resolver_add_function(parser, edit_user_enable);
    resolver_add_function(parser, edit_user_fallback);
    resolver_add_function(parser, del_user_from_system);

    // Users.Role
    resolver_add_function(parser, prevent_delete_if_in_use);
}
