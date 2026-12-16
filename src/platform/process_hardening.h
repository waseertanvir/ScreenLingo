#pragma once

namespace screenlingo::platform {

// A crash dump would contain captured pixels and recognized text, which must
// never reach the disk. Call first thing at startup.
void disableCoreDumps();

// Also stops other processes of the same user from reading our memory. Call
// once the screen-sharing session is set up: the desktop portal identifies
// its callers through /proc, which this makes unreadable to it.
void protectProcessMemory();

}  // namespace screenlingo::platform
