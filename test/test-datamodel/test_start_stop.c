#include "test_datamodel.h"

#include "usermanagement.h"

void test_usermanagement_start(UNUSED void** state) {
    assert_int_equal(_usermanagement_main(AMXO_START, get_test_datamodel(), get_test_parser()), 0);
}

void test_usermanagement_stop(UNUSED void** state) {
    assert_int_equal(_usermanagement_main(AMXO_STOP, get_test_datamodel(), get_test_parser()), 0);
}

void test_entrypoint_unhandled_reason(UNUSED void** state) {
    assert_int_equal(_usermanagement_main(3459, get_test_datamodel(), get_test_parser()), 0);
}