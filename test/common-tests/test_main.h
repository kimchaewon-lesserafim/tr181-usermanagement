#ifndef __TEST_MAIN_H__
#define __TEST_MAIN_H__

#include <amxc/amxc_macros.h>

int test_setup(UNUSED void** state);

int test_teardown(UNUSED void** state);

void test_memleaks(UNUSED void** state);

#endif // __TEST_MAIN_H__