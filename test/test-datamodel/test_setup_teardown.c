#include "test_datamodel.h"
#include "dummy_backend.h"

#define ODL_MOCK_FILEPATH "../mock_odl/mock.odl"
#define ODL_DEFINITION_FILEPATH "../../odl/tr181-usermanagement_definition.odl"

#include "stdlib.h"

typedef struct _test_state_t {
    amxd_dm_t m_datamodel;
    amxo_parser_t m_parser;
    amxb_bus_ctx_t* mp_bus_ctx;
} test_state_t;

static test_state_t test_state = {
    .mp_bus_ctx = NULL,
};

amxd_dm_t* get_test_datamodel() {
    return &test_state.m_datamodel;
}

amxo_parser_t* get_test_parser() {
    return &test_state.m_parser;
}

amxb_bus_ctx_t* get_test_bus_ctx() {
    return test_state.mp_bus_ctx;
}

int test_setup_dummy_backend(UNUSED void** state) {
    amxd_object_t* root_obj = NULL;

    assert_int_equal(amxd_dm_init(&test_state.m_datamodel), amxd_status_ok);
    assert_int_equal(amxo_parser_init(&test_state.m_parser), 0);

    test_register_dummy_be();

    root_obj = amxd_dm_get_root(&test_state.m_datamodel);
    assert_non_null(root_obj);

    // resolver_add_all_functions

    assert_int_equal(amxb_connect(&test_state.mp_bus_ctx, "dummy:/tmp/dummy.sock"), 0);

    amxo_connection_add(&test_state.m_parser,
                        amxb_get_fd(test_state.mp_bus_ctx),
                        connection_read,
                        "dummy:/tmp/dummy.sock",
                        AMXO_BUS,
                        test_state.mp_bus_ctx);
    amxb_register(test_state.mp_bus_ctx, &test_state.m_datamodel);

    assert_int_equal(amxo_parser_parse_file(&test_state.m_parser, ODL_MOCK_FILEPATH, root_obj), 0);
    assert_int_equal(amxo_parser_parse_file(&test_state.m_parser, ODL_DEFINITION_FILEPATH, root_obj), 0);

    amxp_sigmngr_add_signal(NULL, "connection-deleted");

    while(amxp_signal_read() == 0) {
    }

    return 0;
}

int test_teardown_dummy_backend(UNUSED void** state) {
    amxb_free(&test_state.mp_bus_ctx);
    test_unregister_dummy_be();
    amxo_parser_clean(&test_state.m_parser);
    amxd_dm_clean(&test_state.m_datamodel);

    return 0;
}