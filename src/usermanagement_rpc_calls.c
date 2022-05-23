/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2022 SoftAtHome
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

/**********************************************************
* Include files
**********************************************************/

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "usermanagement.h"
#include "rpc_check_credentials.h"
#include "usermanagement_rpc_calls.h"

#include <amxd/amxd_object_event.h>
#include <debug/sahtrace.h>
#include "sdw_entry.h"

/**********************************************************
* Macro definitions
**********************************************************/

/**********************************************************
* Type definitions
**********************************************************/

/**********************************************************
* Variable declarations
**********************************************************/

const char* string_check_credentials_status[check_credentials_num_of_status] = {
    "Credentials_Good",
    "Credentials_Bad_Requested_Username_Not_Supported",
    "Credentials_Bad_Requested_Password_Incorrect",
    "Credentials_Missing",
    "Error_Invalid_Input",
    "Error_Other"
};

/**********************************************************
* Function Prototypes
**********************************************************/

/**********************************************************
* Functions
**********************************************************/

/**
   @brief
   Find user with an username.

   @param[in] users pointer to a object containing all the users.
   @param[in] username Username in string format.
   @param[out] ret_status amxd_status_ok when the there is no error in the function.

   @return
   Pointer to a object containing the found user. NULL if the user is not found.
 */
static amxd_object_t* find_user_with_username(const amxd_object_t* const users, const cstring_t username, amxd_status_t* ret_status) {
    *ret_status = amxd_status_ok;

    amxd_object_for_each(instance, it, users) {
        amxd_object_t* p_user_object = amxc_container_of(it, amxd_object_t, it);
        cstring_t user_username = amxd_object_get_value(cstring_t, p_user_object, SHADOWNAME_NAME, ret_status);
        if(*ret_status != amxd_status_ok) {
            SAH_TRACEZ_ERROR(ME, "Failed to get the Username parameter from the User object.");
            free(user_username);
            goto exit;
        }
        if(username != NULL) {
            if(strcmp(user_username, username) == 0) {
                free(user_username);
                return p_user_object;
            }
        }
        free(user_username);
    }

exit:
    return NULL;
}

/**
   @brief
   Get the roles from the user object.

   @param[in] p_user_object pointer to a object containing the user parameters.
   @param[out] lroles Roles in list format to be iterated.

   @return
   ret_status amxd_status_ok when the there is no error in the function.
 */
static amxd_status_t get_roles_from_user(amxd_object_t* p_user_object, amxc_var_t* lroles) {
    amxd_status_t ret_status = amxd_status_ok;
    const amxc_var_t* const roles = amxd_object_get_param_value(p_user_object, "RoleParticipation");
    const cstring_t role_string = GET_CHAR(roles, NULL);
    if(roles == NULL) {
        SAH_TRACEZ_ERROR(ME, "Failed to get the RoleParticipation parameter from the User object.");
        ret_status = amxd_status_parameter_not_found;
        goto exit;
    }
    when_str_empty(role_string, exit);
    if(amxc_var_convert(lroles, roles, AMXC_VAR_ID_LIST) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to convert the role variable into list.");
        ret_status = amxd_status_unknown_error;
        goto exit;
    }
exit:
    return ret_status;
}

/**
   @brief
   Check if the p_user_object has access to the UI.

   @param[in] p_user_object pointer to a object containing the user parameters.
   @param[out] user_has_role true if the user has the role that allows the access to UI.

   @return
   ret_status amxd_status_ok when the there is no error in the function.
 */
static amxd_status_t check_user_access_to_ui(amxd_object_t* p_user_object, bool* user_has_role) {
    amxd_status_t ret_status = amxd_status_ok;
    amxc_var_t lroles;
    amxc_var_init(&lroles);
    *user_has_role = false;

    ret_status = get_roles_from_user(p_user_object, &lroles);
    when_true(ret_status != amxd_status_ok, exit);

    amxc_var_for_each(role, &lroles) {
        const cstring_t role_string = GET_CHAR(role, NULL);
        when_null(role_string, exit);

        if(strcmp(role_string, "Users.Role.webui-role.") == 0) {
            *user_has_role = true;
            break;
        }
    }
exit:
    amxc_var_clean(&lroles);
    return ret_status;
}

/**
   @brief
   Get password from User object.

   @param[in] p_user_object pointer to a object containing the user parameters.
   @param[out] ret_status amxd_status_ok when the there is no error in the function.

   @return
   Password in string format.
 */
static cstring_t get_password_from_user(amxd_object_t* p_user_object, amxd_status_t* ret_status) {
    const cstring_t user_password = GET_CHAR(amxd_object_get_param_value(p_user_object, SHADOWPASSWD_NAME), NULL);
    if(user_password == NULL) {
        SAH_TRACEZ_ERROR(ME, "User's password is NULL.");
        *ret_status = amxd_status_parameter_not_found;
        goto exit;
    }

exit:
    return (cstring_t) user_password;
}

/**
   @brief
   Validate username.

   @param[in] username Username in string format.

   @return
   true if it's a valid username input.
 */
static bool validate_str_username(const cstring_t username) {
    bool valid_str = false;

    when_null_trace(username, exit, ERROR, "Username argument is NULL.");
    when_str_empty(username, exit);
    when_true(strlen(username) > 64, exit);
    valid_str = true;
exit:
    return valid_str;
}

/**
   @brief
   Validate password.

   @param[in] password Password in string format.

   @return
   true if it's a valid password input.
 */
static bool validate_str_password(const cstring_t password) {
    bool valid_str = false;

    when_null_trace(password, exit, ERROR, "Password argument is NULL.");
    when_true(strlen(password) > 64, exit);
    valid_str = true;
exit:
    return valid_str;
}

amxd_status_t _CheckCredentialsDiagnostics(UNUSED amxd_object_t* object, UNUSED amxd_function_t* func, amxc_var_t* args, amxc_var_t* ret) {
    amxd_status_t ret_status = amxd_status_ok;
    amxd_object_t* p_user_object = NULL;
    amxd_object_t* users = NULL;
    bool user_has_role = false;
    bool valid_str = false;
    cstring_t user_password;
    const cstring_t input_username = GET_CHAR(args, CHECK_CREDENTIALS_USERNAME);
    const cstring_t input_password = GET_CHAR(args, CHECK_CREDENTIALS_PASSWORD);


    amxc_var_set_type(ret, AMXC_VAR_ID_HTABLE);

    //Validate input arguments
    valid_str = validate_str_username(input_username);
    if(valid_str == false) {
        SAH_TRACEZ_ERROR(ME, "Failed to read the username input.");
        amxc_var_add_key(cstring_t, ret, STATUS_KEY, CREDENTIAL_STATUS(error_invalid_input));
        goto exit;
    }

    valid_str = validate_str_password(input_password);
    if(valid_str == false) {
        SAH_TRACEZ_ERROR(ME, "Failed to read the password input.");
        amxc_var_add_key(cstring_t, ret, STATUS_KEY, CREDENTIAL_STATUS(error_invalid_input));
        goto exit;
    }

    //Get Users object that contains the list of Users
    users = amxd_dm_findf(usermanagement_get_dm(), "Users.User.");
    if(users == NULL) {
        SAH_TRACEZ_ERROR(ME, "Users object is NULL.");
        amxc_var_add_key(cstring_t, ret, STATUS_KEY, CREDENTIAL_STATUS(error_other));
        goto exit;
    }

    //Find user with the username
    p_user_object = find_user_with_username(users, input_username, &ret_status);
    if(ret_status != amxd_status_ok) {
        amxc_var_add_key(cstring_t, ret, STATUS_KEY, CREDENTIAL_STATUS(error_other));
        ret_status = amxd_status_ok;
        goto exit;
    }

    if(p_user_object == NULL) {
        SAH_TRACEZ_ERROR(ME, "Failed to find user with Username = %s.", input_username);
        amxc_var_add_key(cstring_t, ret, STATUS_KEY, CREDENTIAL_STATUS(credentials_missing));
        goto exit;
    }

    //Compare the passwords
    user_password = get_password_from_user(p_user_object, &ret_status);
    if(ret_status != amxd_status_ok) {
        SAH_TRACEZ_ERROR(ME, "Failed to get the Password parameter from the User object.");
        amxc_var_add_key(cstring_t, ret, STATUS_KEY, CREDENTIAL_STATUS(error_other));
        ret_status = amxd_status_ok;
        goto exit;
    }

    if(strcmp(input_password, user_password) != 0) {
        SAH_TRACEZ_ERROR(ME, "Password incorrect.");
        amxc_var_add_key(cstring_t, ret, STATUS_KEY, CREDENTIAL_STATUS(password_incorrect));
        goto exit;
    }

    //Check user permission to access the user interface
    ret_status = check_user_access_to_ui(p_user_object, &user_has_role);
    if(ret_status != amxd_status_ok) {
        amxc_var_add_key(cstring_t, ret, STATUS_KEY, CREDENTIAL_STATUS(error_other));
        ret_status = amxd_status_ok;
        goto exit;
    }
    if(user_has_role == false) {
        SAH_TRACEZ_ERROR(ME, "Invalid access to the UI.");
        amxc_var_add_key(cstring_t, ret, STATUS_KEY, CREDENTIAL_STATUS(username_not_supported));
        goto exit;
    }

    amxc_var_add_key(cstring_t, ret, STATUS_KEY, CREDENTIAL_STATUS(credentials_good));
exit:
    return ret_status;
}

