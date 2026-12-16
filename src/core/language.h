#pragma once

#include <string>

namespace screenlingo {

// Languages are identified by the codes the translation models use: ISO 639-1
// where one exists ("de", "en"), with a script suffix where it matters
// ("zh-Hans").
struct LanguagePair {
    std::string source;
    std::string target;

    friend bool operator==(const LanguagePair&, const LanguagePair&) = default;
};

}  // namespace screenlingo
