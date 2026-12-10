#include "memory.h"

namespace core {
    static HANDLE g_processHandle = NULL;
    HANDLE GetHandle() { return g_processHandle; }
    void   SetHandle(HANDLE h) { g_processHandle = h; }
}
