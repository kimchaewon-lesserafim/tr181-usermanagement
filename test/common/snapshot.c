#include "snapshot.h"
#include "common_test_data.h"

void snapshot_init(snapshot_t* p_snapshot) {
    filebuffer_init_filename(&p_snapshot->m_passwd_snapshot, PASSWD_FILENAME);
    filebuffer_init_filename(&p_snapshot->m_shadow_snapshot, SHADOW_FILENAME);
    filebuffer_init_filename(&p_snapshot->m_group_snapshot, GROUP_FILENAME);
}

void snapshot_clean(snapshot_t* p_snapshot) {
    filebuffer_clean(&p_snapshot->m_passwd_snapshot);
    filebuffer_clean(&p_snapshot->m_shadow_snapshot);
    filebuffer_clean(&p_snapshot->m_group_snapshot);
}

bool snapshot_state_changed(const snapshot_t* p_snapshot) {
    snapshot_t new_snapshot;
    snapshot_init(&new_snapshot);

    bool res = !filebuffer_equals(&p_snapshot->m_passwd_snapshot, &new_snapshot.m_passwd_snapshot) ||
        !filebuffer_equals(&p_snapshot->m_shadow_snapshot, &new_snapshot.m_shadow_snapshot) ||
        !filebuffer_equals(&p_snapshot->m_group_snapshot, &new_snapshot.m_group_snapshot);

    snapshot_clean(&new_snapshot);

    return res;
}