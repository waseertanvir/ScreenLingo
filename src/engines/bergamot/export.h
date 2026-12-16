#pragma once

// The bergamot engine is a shared library that hides every symbol except
// these, so the copies of protobuf and PCRE2 it carries stay private to it.
#ifdef _WIN32
#ifdef SCREENLINGO_BERGAMOT_BUILDING
#define SCREENLINGO_BERGAMOT_API __declspec(dllexport)
#else
#define SCREENLINGO_BERGAMOT_API __declspec(dllimport)
#endif
#else
#define SCREENLINGO_BERGAMOT_API __attribute__((visibility("default")))
#endif
