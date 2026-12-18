#include "platform/system_language.h"

#include <windows.h>

#include <string_view>

namespace screenlingo::platform {

namespace {

constexpr std::string_view FALLBACK_LANGUAGE = "en";

// "de-DE" and "zh-Hans-CN" both start with the language code.
std::string languageCodeOf(std::wstring_view localeName) {
    const auto code = localeName.substr(0, localeName.find(L'-'));
    std::string ascii;
    ascii.reserve(code.size());
    for (const wchar_t character : code) {
        ascii.push_back(static_cast<char>(character));
    }
    return ascii;
}

}  // namespace

std::string systemLanguage() {
    wchar_t localeName[LOCALE_NAME_MAX_LENGTH]{};  // NOLINT(*-avoid-c-arrays): Win32 buffer
    const LANGID language = GetUserDefaultUILanguage();
    if (LCIDToLocaleName(MAKELCID(language, SORT_DEFAULT), localeName, LOCALE_NAME_MAX_LENGTH, 0) ==
        0) {
        return std::string{FALLBACK_LANGUAGE};
    }
    auto code = languageCodeOf(localeName);
    return code.empty() ? std::string{FALLBACK_LANGUAGE} : code;
}

}  // namespace screenlingo::platform
