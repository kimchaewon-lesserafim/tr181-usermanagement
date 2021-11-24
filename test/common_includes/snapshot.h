#ifndef __SNAPSHOT_H__
#define __SNAPSHOT_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "filebuffer.h"

typedef struct _snapshot {
    filebuffer_t m_passwd_snapshot;
    filebuffer_t m_shadow_snapshot;
    filebuffer_t m_group_snapshot;
} snapshot_t;

void snapshot_init(snapshot_t* p_snapshot);

void snapshot_clean(snapshot_t* p_snapshot);

bool snapshot_state_changed(const snapshot_t* p_snapshot);

#ifdef __cplusplus
}
#endif

#endif // __SNAPSHOT_H__
