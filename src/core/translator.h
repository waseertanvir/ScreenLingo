#pragma once

#include <span>
#include <stop_token>
#include <string>
#include <vector>

#include "core/language.h"

namespace screenlingo {

class Translator {
public:
    Translator() = default;
    Translator(const Translator&) = delete;
    Translator& operator=(const Translator&) = delete;
    Translator(Translator&&) = delete;
    Translator& operator=(Translator&&) = delete;
    virtual ~Translator() = default;

    [[nodiscard]] virtual bool supports(const LanguagePair& pair) const = 0;

    // Translates every text in one batch, which is much faster than one call
    // per text. Returns one translation per text, or none when stop was requested.
    virtual std::vector<std::string> translate(std::span<const std::string> texts,
                                               const LanguagePair& pair, std::stop_token stop) = 0;
};

}  // namespace screenlingo
