#ifndef __FILEBUFFER_H__
#define __FILEBUFFER_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

typedef struct _filebuffer {
    int m_size;
    char* mp_buffer;
} filebuffer_t;

void filebuffer_init(filebuffer_t* p_to_init, int file_descriptor);

void filebuffer_init_filename(filebuffer_t* p_to_init, const char* filename);

void filebuffer_clean(filebuffer_t* p_to_clean);

bool filebuffer_equals(const filebuffer_t* p_first, const filebuffer_t* p_second);

char* filebuffer_get_str_copy(const filebuffer_t* p_buf, int offset, int size);

#ifdef __cplusplus
}
#endif

#endif // __FILEBUFFER_H__