#pragma once

namespace screenlingo::platform {

// A crash dump would contain captured pixels and recognized text, which must
// never reach the disk.
void disableCoreDumps();

}  // namespace screenlingo::platform
