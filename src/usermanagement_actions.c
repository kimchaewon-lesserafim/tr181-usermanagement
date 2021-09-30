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
