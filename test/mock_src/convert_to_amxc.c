#include "convert_to_amxc.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

void fill_group_parameters(amxc_var_t* const p_to_fill, const group_dm_object_t* p_group, bool enable_id) {
    amxc_var_add_key(cstring_t, p_to_fill, "Alias", p_group->m_alias);
    amxc_var_add_key(bool, p_to_fill, "Enable", p_group->m_enable);

    if(enable_id) {
        amxc_var_add_key(uint32_t, p_to_fill, "GroupID", p_group->m_group_id);
    }

    amxc_var_add_key(cstring_t, p_to_fill, "Groupname", p_group->m_group_name);
    amxc_var_add_key(csv_string_t, p_to_fill, "RoleParticipation", p_group->m_role_participation);
    amxc_var_add_key(bool, p_to_fill, "StaticGroup", p_group->m_static_group);
}

amxc_var_t* convert_group_to_amxc_var(const group_dm_object_t* p_group, bool enable_id) {
    amxc_var_t* p_variant;
    amxc_var_t* p_keys_variant;
    amxc_var_t* p_param_variant;

    amxc_var_new(&p_variant);
    amxc_var_set_type(p_variant, AMXC_VAR_ID_HTABLE);

    amxc_var_add_key(uint32_t, p_variant, "index", p_group->m_index);
    p_keys_variant = amxc_var_add_key(amxc_htable_t, p_variant, "keys", NULL);

    amxc_var_add_key(cstring_t, p_keys_variant, "Alias", p_group->m_alias);

    if(enable_id) {
        amxc_var_add_key(uint32_t, p_keys_variant, "GroupID", p_group->m_group_id);
    }

    amxc_var_add_key(cstring_t, p_keys_variant, "Groupname", p_group->m_group_name);

    amxc_var_add_key(cstring_t, p_variant, "name", p_group->m_alias);
    amxc_var_add_key(cstring_t, p_variant, "object", "Users.Group.");
    p_param_variant = amxc_var_add_key(amxc_htable_t, p_variant, "parameters", NULL);

    fill_group_parameters(p_param_variant, p_group, enable_id);

    amxc_var_add_key(cstring_t, p_variant, "path", "Users.Group.");

    return p_variant;
}

void fill_user_parameters(amxc_var_t* const p_to_fill, const user_dm_object_t* p_user) {
    amxc_var_add_key(cstring_t, p_to_fill, "Alias", p_user->m_alias);
    amxc_var_add_key(uint32_t, p_to_fill, "UserID", p_user->m_user_id);
    amxc_var_add_key(cstring_t, p_to_fill, "Username", p_user->m_username);
    amxc_var_add_key(bool, p_to_fill, "Enable", p_user->m_enable);
    amxc_var_add_key(cstring_t, p_to_fill, "GroupParticipation", p_user->m_group_participation);
    amxc_var_add_key(cstring_t, p_to_fill, "RoleParticipation", p_user->m_role_participation);
    amxc_var_add_key(cstring_t, p_to_fill, "Language", p_user->m_language);
    amxc_var_add_key(cstring_t, p_to_fill, "Password", p_user->m_password);
    amxc_var_add_key(bool, p_to_fill, "RemoteAccessCapable", p_user->m_remote_access_capable);
    amxc_var_add_key(bool, p_to_fill, "StaticUser", p_user->m_static_user);
    amxc_var_add_key(cstring_t, p_to_fill, "X_PRPL-COM_HomeDirectory", p_user->m_homedir);
    amxc_var_add_key(cstring_t, p_to_fill, "Shell", p_user->m_shell);
}

amxc_var_t* convert_user_to_amxc_var(const user_dm_object_t* p_user) {
    amxc_var_t* p_variant;
    amxc_var_t* p_keys_variant;
    amxc_var_t* p_param_variant;

    amxc_var_new(&p_variant);
    amxc_var_set_type(p_variant, AMXC_VAR_ID_HTABLE);

    amxc_var_add_key(uint32_t, p_variant, "index", p_user->m_index);
    p_keys_variant = amxc_var_add_key(amxc_htable_t, p_variant, "keys", NULL);

    amxc_var_add_key(cstring_t, p_keys_variant, "Alias", p_user->m_alias);
    amxc_var_add_key(uint32_t, p_keys_variant, "UserID", p_user->m_user_id);
    amxc_var_add_key(cstring_t, p_keys_variant, "Username", p_user->m_username);

    amxc_var_add_key(cstring_t, p_variant, "name", p_user->m_alias);
    amxc_var_add_key(cstring_t, p_variant, "object", "Users.User.");
    p_param_variant = amxc_var_add_key(amxc_htable_t, p_variant, "parameters", NULL);

    fill_user_parameters(p_param_variant, p_user);

    amxc_var_add_key(cstring_t, p_variant, "path", "Users.User.");

    return p_variant;
}

amxc_var_t* convert_user_to_amxc_var_edit_string(const user_dm_object_t* p_user, const char* param_name, const char* before, const char* after) {
    amxc_var_t* p_variant;

    amxc_var_new(&p_variant);
    amxc_var_set_type(p_variant, AMXC_VAR_ID_HTABLE);

    const char* prefix = "Users.User.";
    int path_size = strlen(prefix) + strlen(p_user->m_alias);
    char* path = calloc(path_size + 1, sizeof(char));
    memcpy(path, prefix, strlen(prefix));
    memcpy(path + strlen(prefix), p_user->m_alias, strlen(p_user->m_alias));
    char* index_path = calloc(strlen(prefix) + 16, sizeof(char));
    sprintf(index_path, "Users.User.%d.", p_user->m_index);

    amxc_var_add_key(cstring_t, p_variant, "object", path);
    amxc_var_add_key(cstring_t, p_variant, "path", index_path);

    amxc_var_t* param_variant = amxc_var_add_key(amxc_htable_t, p_variant, "parameters", NULL);
    amxc_var_t* change_variant = amxc_var_add_key(amxc_htable_t, param_variant, param_name, NULL);
    amxc_var_add_key(cstring_t, change_variant, "from", before);
    amxc_var_add_key(cstring_t, change_variant, "to", after);

    free(path);
    free(index_path);

    return p_variant;
}

void fill_shell_parameters(amxc_var_t* const p_to_fill, const shell_dm_object_t* p_shell) {
    amxc_var_add_key(cstring_t, p_to_fill, "Alias", p_shell->m_alias);
    amxc_var_add_key(cstring_t, p_to_fill, "Name", p_shell->m_name);
    amxc_var_add_key(bool, p_to_fill, "Enable", p_shell->m_enable);
}