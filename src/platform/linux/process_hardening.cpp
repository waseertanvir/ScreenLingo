#include "platform/process_hardening.h"

#include <sys/prctl.h>
#include <sys/resource.h>

namespace screenlingo::platform {

void disableCoreDumps() {
    const rlimit noCoreFile{.rlim_cur = 0, .rlim_max = 0};
    setrlimit(RLIMIT_CORE, &noCoreFile);
    // Also stops other processes of the same user from attaching or reading our memory.
    prctl(PR_SET_DUMPABLE, 0);
}

}  // namespace screenlingo::platform
