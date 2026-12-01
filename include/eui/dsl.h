#pragma once

#include "core/dsl.h"

#include <string>

namespace eui {

/** @copydoc core::dsl::Ui */
using Ui = core::dsl::Ui;
/** @copydoc core::dsl::Screen */
using Screen = core::dsl::Screen;

/** @brief 把 Unicode codepoint 编码为 UTF-8 字符串。 */
inline std::string utf8(unsigned int codepoint) {
    std::string result;
    if (codepoint <= 0x7F) {
        result.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7FF) {
        result.push_back(static_cast<char>(0xC0 | ((codepoint >> 6) & 0x1F)));
        result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint <= 0xFFFF) {
        result.push_back(static_cast<char>(0xE0 | ((codepoint >> 12) & 0x0F)));
        result.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else {
        result.push_back(static_cast<char>(0xF0 | ((codepoint >> 18) & 0x07)));
        result.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        result.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
    return result;
}

namespace dsl {

/** @copydoc core::dsl::HitTestMode */
using HitTestMode = core::dsl::HitTestMode;

} // namespace dsl

/** @copydoc core::dsl::LoaderMode */
using LoaderMode = core::dsl::LoaderMode;

} // namespace eui
