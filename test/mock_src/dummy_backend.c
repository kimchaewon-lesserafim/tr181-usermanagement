#include <stdlib.h>

#include "dummy_backend.h"

typedef struct _dummy_ctx {
    int fd;
} dummy_ctx_t;

static void* amxb_dummy_connect(UNUSED const char* host,
                                UNUSED const char* port,
                                UNUSED const char* path,
                                UNUSED amxp_signal_mngr_t* sigmngr) {
    static int cur_fd = 100;
    dummy_ctx_t* d = calloc(1, sizeof(dummy_ctx_t));
    d->fd = cur_fd++;
    return d;
}

static int amxb_dummy_disconnect(UNUSED void* ctx) {
    return 0;
}

static int amxb_dummy_get_fd(UNUSED void* const ctx) {
    dummy_ctx_t* d = (dummy_ctx_t*) ctx;
    return d->fd;
}

static void amxb_dummy_free(void* ctx) {
    free(ctx);
}

static int amxb_dummy_register(UNUSED void* const ctx,
                               UNUSED amxd_dm_t* const dm) {
    return 0;
}

static amxb_be_funcs_t amxb_dummy_impl = {
    .connect = amxb_dummy_connect,
    .disconnect = amxb_dummy_disconnect,
    .get_fd = amxb_dummy_get_fd,
    .read = NULL,
    .invoke = NULL,
    .async_invoke = NULL,
    .wait_request = NULL,
    .close_request = NULL,
    .subscribe = NULL,
    .unsubscribe = NULL,
    .free = amxb_dummy_free,
    .register_dm = amxb_dummy_register,
    .name = "dummy",
    .size = sizeof(amxb_be_funcs_t),
};

static amxb_version_t sup_min_lib_version = {
    .major = 2,
    .minor = 0,
    .build = 0
};

static amxb_version_t sup_max_lib_version = {
    .major = 2,
    .minor = -1,
    .build = -1
};

static amxb_version_t dummy_be_version = {
    .major = 0,
    .minor = 0,
    .build = 0,
};

amxb_be_info_t amxb_dummy_be_info = {
    .min_supported = &sup_min_lib_version,
    .max_supported = &sup_max_lib_version,
    .be_version = &dummy_be_version,
    .name = "dummy",
    .description = "AMXB Dummy Backend for testing",
    .funcs = &amxb_dummy_impl,
};

int test_register_dummy_be(void) {
    return amxb_be_register(&amxb_dummy_impl);
}

int test_unregister_dummy_be(void) {
    return amxb_be_unregister(&amxb_dummy_impl);
}

void connection_read(UNUSED int fd, UNUSED void* priv) {
    // Do nothing
}
