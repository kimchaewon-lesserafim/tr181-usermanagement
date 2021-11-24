#include "test_sysconf.h"

void test_add_group(UNUSED void** state) {
    filebuffer_t orig_group_file;
    filebuffer_t new_group_file;

    filebuffer_init_filename(&orig_group_file, GROUP_FILENAME);

    assert_int_equal(sysconf_add_group(get_testgroup_one()), 0);

    filebuffer_init_filename(&new_group_file, GROUP_FILENAME);

    char* new_data = filebuffer_get_str_copy(&new_group_file, orig_group_file.m_size, 0);
    const char* expected = TESTGROUP_ONE_GRP_ENTRY;

    assert_int_equal(strncmp(new_data, expected, strlen(expected)), 0);
    assert_int_equal(memcmp(orig_group_file.mp_buffer, new_group_file.mp_buffer, orig_group_file.m_size), 0);

    free(new_data);
    filebuffer_clean(&orig_group_file);
    filebuffer_clean(&new_group_file);
}