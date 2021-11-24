#include "filebuffer.h"

#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <string.h>

void filebuffer_init(filebuffer_t* p_to_init, int file_descriptor) {
    lseek(file_descriptor, 0, SEEK_SET);
    struct stat file_stats;
    fstat(file_descriptor, &file_stats);
    p_to_init->m_size = file_stats.st_size;
    p_to_init->mp_buffer = calloc(p_to_init->m_size, sizeof(char));
    read(file_descriptor, p_to_init->mp_buffer, p_to_init->m_size);
    lseek(file_descriptor, 0, SEEK_SET);
}

void filebuffer_init_filename(filebuffer_t* p_to_init, const char* filename) {
    int file_descriptor = open(filename, O_RDONLY);
    lseek(file_descriptor, 0, SEEK_SET);
    filebuffer_init(p_to_init, file_descriptor);
    close(file_descriptor);
}

void filebuffer_clean(filebuffer_t* p_to_clean) {
    free(p_to_clean->mp_buffer);
    p_to_clean->mp_buffer = NULL;
    p_to_clean->m_size = 0;
}

bool filebuffer_equals(const filebuffer_t* p_first, const filebuffer_t* p_second) {
    if(p_first->m_size != p_second->m_size) {
        return false;
    }
    int cmp_res = memcmp(p_first->mp_buffer, p_second->mp_buffer, p_first->m_size);
    return cmp_res == 0;
}

char* filebuffer_get_str_copy(const filebuffer_t* p_buf, int offset, int size) {
    if(offset >= p_buf->m_size) {
        // Offset is too high, just return NULL
        return NULL;
    }
    if((size == 0) || (offset + size > p_buf->m_size)) {
        // Size is too big, copy until end of buffer
        size = p_buf->m_size - offset;
    }
    char* retval = (char*) calloc(size + 1, sizeof(char));
    memcpy(retval, p_buf->mp_buffer + offset, size);
    return retval;
}