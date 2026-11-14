#include <dlfcn.h>
// Isolated integration fixture only: redirect the unmodified client's library
// lookup to a test shared library. Never install or alter a system MTS master.
inline void* natura_mts_test_open(const char*,int mode){return dlopen(NATURA_MTS_TEST_LIBRARY,mode);}
#define dlopen natura_mts_test_open
