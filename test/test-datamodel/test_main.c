#include "test_datamodel.h"
#include "util.h"

static int test_setup_plugin(UNUSED void** state) {
    assert_int_equal(_usermanagement_main(AMXO_START, get_test_datamodel(), get_test_parser()), 0);
    return 0;
}

static int test_teardown_plugin(UNUSED void** state) {
    assert_int_equal(_usermanagement_main(AMXO_STOP, get_test_datamodel(), get_test_parser()), 0);
    return 0;
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_usermanagement_start),
        cmocka_unit_test(test_usermanagement_stop),
        cmocka_unit_test(test_entrypoint_unhandled_reason),
        cmocka_unit_test(test_add_group),
        cmocka_unit_test_setup_teardown(test_add_user, test_setup_plugin, test_teardown_plugin),
        cmocka_unit_test_setup_teardown(test_edit_user_homedir, test_setup_plugin, test_teardown_plugin),
        cmocka_unit_test_setup_teardown(test_edit_user_shell, test_setup_plugin, test_teardown_plugin),
        cmocka_unit_test(test_check_delete_group),
        cmocka_unit_test(test_check_update_id)
    };

    return cmocka_run_group_tests(tests, test_setup_dummy_backend, test_teardown_dummy_backend);
}