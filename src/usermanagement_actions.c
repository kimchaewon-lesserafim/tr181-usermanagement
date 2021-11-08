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
#include "usermanagement.h"
#include "dm_usermanagement.h"

#include <amxd/amxd_object.h>

amxd_status_t _delete_instance_if_false(amxd_object_t* object,
                                        UNUSED amxd_param_t* param,
                                        amxd_action_t reason,
                                        const amxc_var_t* const args,
                                        UNUSED amxc_var_t* const retval,
                                        void* priv) {

    amxd_status_t status = amxd_status_unknown_error;
    const char* parameter_name = NULL;
    uint32_t instance_index = 0;
    amxd_object_t* instance_to_delete = NULL;
    bool delete_not_allowed = true;

    if(reason != action_object_del_inst) {
        status = amxd_status_function_not_implemented;
        goto leave;
    }

    if(priv == NULL) {
        status = amxd_status_invalid_function_argument;
        goto leave;
    }

    parameter_name = amxc_var_constcast(cstring_t, (amxc_var_t*) priv);
    instance_index = GET_UINT32(args, "index");

    instance_to_delete = amxd_object_get_instance(object, NULL, instance_index);
    if(instance_to_delete == NULL) {
        status = amxd_status_object_not_found;
        goto leave;
    }
    delete_not_allowed = amxd_object_get_bool(instance_to_delete, parameter_name, &status);

    if(status != amxd_status_ok) {
        goto leave;
    }

    if(delete_not_allowed) {
        status = amxd_status_invalid_action;
    } else {
        status = amxd_status_ok;
    }

leave:
    return status;
}
