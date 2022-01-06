#include "test_sysconf.h"

void test_add_user_passwd(UNUSED void** state) {
    filebuffer_t orig_passwd_file;
    filebuffer_t new_passwd_file;

    filebuffer_init_filename(&orig_passwd_file, PASSWD_FILENAME);

    assert_int_equal(sysconf_add_group(get_testgroup_one()), 0);
    assert_int_equal(sysconf_add_user(get_testuser_one()), 0);

    filebuffer_init_filename(&new_passwd_file, PASSWD_FILENAME);

    char* new_data = filebuffer_get_str_copy(&new_passwd_file, orig_passwd_file.m_size, 0);
    const char* expected = TESTUSER_ONE_PASSWD_ENTRY;

    assert_int_equal(strncmp(new_data, expected, strlen(expected)), 0);
    assert_int_equal(memcmp(orig_passwd_file.mp_buffer, new_passwd_file.mp_buffer, orig_passwd_file.m_size), 0);

    free(new_data);
    filebuffer_clean(&orig_passwd_file);
    filebuffer_clean(&new_passwd_file);
}

void test_add_user_shadow(UNUSED void** state) {
    filebuffer_t orig_shadow_file;
    filebuffer_t new_shadow_file;

    filebuffer_init_filename(&orig_shadow_file, SHADOW_FILENAME);

    assert_int_equal(sysconf_add_group(get_testgroup_one()), 0);
    assert_int_equal(sysconf_add_user(get_testuser_one()), 0);

    filebuffer_init_filename(&new_shadow_file, SHADOW_FILENAME);

    char* new_data = filebuffer_get_str_copy(&new_shadow_file, orig_shadow_file.m_size, 0);
    const char* expected_prefix = TESTUSER_ONE_NAME ":";

    char* expected_postfix = calloc(BUFFER_SIZE, sizeof(char));
    sprintf(expected_postfix, ":%ld:0:99999:7:::", time(NULL) / SECONDS_PER_DAY);

    amxc_string_t last_line_str;
    amxc_llist_t last_line_splitted;
    amxc_string_init(&last_line_str, strlen(new_data));
    amxc_llist_init(&last_line_splitted);
    amxc_string_set(&last_line_str, new_data);
    amxc_string_split_to_llist(&last_line_str, &last_line_splitted, ':');

    const amxc_string_t* passwd_hash_str = amxc_string_get_from_llist(&last_line_splitted, 1);
    const char* passwd_hash = amxc_string_get(passwd_hash_str, 0);

    int passwd_hash_start = strlen(expected_prefix);
    int passwd_hash_len = amxc_string_text_length(passwd_hash_str);

    assert_int_equal(strncmp(new_data, expected_prefix, strlen(expected_prefix)), 0);
    assert_int_equal(strcmp(crypt(TESTUSER_ONE_PASSWORD, passwd_hash), passwd_hash), 0);
    assert_int_equal(strncmp(new_data + passwd_hash_start + passwd_hash_len, expected_postfix, strlen(expected_postfix)), 0);

    assert_int_equal(memcmp(orig_shadow_file.mp_buffer, new_shadow_file.mp_buffer, orig_shadow_file.m_size), 0);

    free(new_data);
    free(expected_postfix);
    amxc_string_clean(&last_line_str);
    amxc_llist_clean(&last_line_splitted, amxc_string_list_it_free);
    filebuffer_clean(&orig_shadow_file);
    filebuffer_clean(&new_shadow_file);
}

void test_add_user_group(UNUSED void** state) {
    filebuffer_t orig_group_file;
    filebuffer_t new_group_file;

    assert_int_equal(sysconf_add_group(get_testgroup_one()), 0);
    filebuffer_init_filename(&orig_group_file, GROUP_FILENAME);

    assert_int_equal(sysconf_add_user(get_testuser_one()), 0);
    filebuffer_init_filename(&new_group_file, GROUP_FILENAME);

    char* new_data = filebuffer_get_str_copy(&new_group_file, orig_group_file.m_size - 1, 0);
    const char* expected = TESTUSER_ONE_NAME;

    assert_int_equal(strncmp(new_data, expected, strlen(expected)), 0);
    assert_int_equal(memcmp(orig_group_file.mp_buffer, new_group_file.mp_buffer, orig_group_file.m_size - 1), 0);

    free(new_data);
    filebuffer_clean(&orig_group_file);
    filebuffer_clean(&new_group_file);
}

void test_add_user_invalid_passwd_shadow(UNUSED void** state) {
    filebuffer_t orig_shadow_file;
    filebuffer_t new_shadow_file;

    filebuffer_init_filename(&orig_shadow_file, SHADOW_FILENAME);

    userdata_t testuser = *get_testuser_one();
    testuser.password = "\x7f";

    assert_int_equal(sysconf_add_group(get_testgroup_one()), 0);
    assert_int_equal(sysconf_add_user(&testuser), 0);

    filebuffer_init_filename(&new_shadow_file, SHADOW_FILENAME);

    char* new_data = filebuffer_get_str_copy(&new_shadow_file, orig_shadow_file.m_size, 0);

    char* expected_postfix = calloc(BUFFER_SIZE, sizeof(char));
    sprintf(expected_postfix, TESTUSER_ONE_NAME ":*:%ld:0:99999:7:::\n", time(NULL) / SECONDS_PER_DAY);

    assert_int_equal(strncmp(new_data, expected_postfix, strlen(expected_postfix)), 0);

    assert_int_equal(memcmp(orig_shadow_file.mp_buffer, new_shadow_file.mp_buffer, orig_shadow_file.m_size), 0);

    free(new_data);
    free(expected_postfix);
    filebuffer_clean(&orig_shadow_file);
    filebuffer_clean(&new_shadow_file);
}