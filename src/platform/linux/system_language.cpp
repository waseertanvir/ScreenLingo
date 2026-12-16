#include "platform/system_language.h"

#include <array>
#include <cstdlib>
#include <string_view>

namespace screenlingo::platform {

namespace {

constexpr std::string_view FALLBACK_LANGUAGE = "en";

// The order POSIX uses to pick the language of messages.
constexpr std::array<const char*, 4> LOCALE_VARIABLES{"LANGUAGE", "LC_ALL", "LC_MESSAGES", "LANG"};

// "de_DE.UTF-8" and "de:en" both start with the language code.
std::string_view languageCodeOf(std::string_view locale) {
    return locale.substr(0, locale.find_first_of("_.:@"));
}

bool isUsable(std::string_view language) {
    return !language.empty() && language != "C" && language != "POSIX";
}

}  // namespace

std::string systemLanguage() {
    for (const char* variable : LOCALE_VARIABLES) {
        const char* value =
            std::getenv(variable);  // NOLINT(concurrency-mt-unsafe): read at startup
        if (value == nullptr) {
            continue;
        }
        const auto language = languageCodeOf(value);
        if (isUsable(language)) {
            return std::string{language};
        }
    }
    return std::string{FALLBACK_LANGUAGE};
}

}  // namespace screenlingo::platform
