#include <stdio.h>
#include <debug/sahtrace.h>

#include "usermanagement.h"

typedef struct _usermanagement_t {
    amxd_dm_t* datamodel;
    amxo_parser_t* odlparser;
} _usermanagement_t;

static _usermanagement_t app;

amxd_dm_t* usermanagement_get_dm(void) {
    return app.datamodel;
}

amxo_parser_t* usernamagement_get_parser(void) {
    return app.odlparser;
}

int _usermanagement_main(int reason, amxd_dm_t* dm, amxo_parser_t* parser) {
    switch(reason) {
    case AMXO_START: {
        SAH_TRACEZ_INFO("usermngment", "User management plugin started");
        app.datamodel = dm;
        app.odlparser = parser;
        break;
    }
    case AMXO_STOP: {
        SAH_TRACEZ_INFO("usermngment", "User management plugin stopped");
        app.datamodel = NULL;
        app.odlparser = NULL;
        break;
    }
    default: {
        break;
    }
    }
    return 0;
}
