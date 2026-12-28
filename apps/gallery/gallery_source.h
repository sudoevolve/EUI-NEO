#pragma once

#include <algorithm>
#include <initializer_list>
#include <string>
#include <string_view>

namespace gallery {

// Gallery declarations start on their own line. Stop at the first statement
// terminator outside the chain, including nested callbacks and child builders.
inline std::string declaration(const std::string_view* line, const std::string_view* end) {
    const auto indent = line->find_first_not_of(" \t");
    std::string code;
    int depth = 0;
    for (; line != end; ++line) {
        const auto first = line->find_first_not_of(" \t");
        const auto text = line->substr(first == std::string_view::npos ? line->size() : std::min(indent, first));
        char quote = 0;
        for (std::size_t i = 0; i < text.size(); ++i) {
            const char c = text[i];
            if (quote) {
                if (c == '\\') ++i;
                else if (c == quote) quote = 0;
            } else if (c == '/' && i+1 < text.size() && text[i+1] == '/') break;
            else if (c == '"' || c == '\'') quote = c;
            else if (c == '(') ++depth;
            else if (c == ')') --depth;
            else if (c == ';' && depth == 0) return code.append(text.substr(0, i+1));
        }
        code.append(text).push_back('\n');
    }
    return {};
}

inline const std::initializer_list<std::string_view> files[] = {
#include "gallery_index.inc"
};

inline std::string starterFor(const std::string& source) {
    constexpr std::string_view textPrefix = "\nui.text(\"";
    const auto text = source.find(textPrefix);
    std::string factory;
    if (text != std::string::npos) {
        const auto start = text + textPrefix.size();
        const auto end = source.find('"', start);
        if (end == std::string::npos) return {};
        factory = "ui.text(\"example." + source.substr(start, end - start) + "\")";
    } else {
        const auto begin = source.find("components::");
        const auto end = source.find('(', begin);
        if (begin == std::string::npos || end == std::string::npos) return {};
        factory = source.substr(begin, end-begin+1);
    }
    // Keep the selected input mode or numeric base when simplifying the example.
    std::string_view variant;
    if (factory == "components::input(" || factory == "components::stepper(") {
        for (std::string_view option : {".password()", ".multiline(true)", ".base(16)", ".base(2)"})
            if (source.find(option) != std::string::npos) { variant = option; break; }
    }
    for (const auto& file : files) {
        if (*file.begin() != "gallery_starters.h") continue;
        for (auto line = file.begin()+1; line != file.end(); ++line) {
            if (line->find(factory) == std::string_view::npos) continue;
            auto code = declaration(line, file.end());
            if (!code.empty() && code.find(variant) != std::string::npos) return code + "\n";
        }
    }
    return {};
}

inline std::string sourceFor(const std::string& id) {
    const auto endsWith = [&](std::string_view part) {
        return id == part || (id.size() > part.size() && id[id.size()-part.size()-1] == '.' &&
                              id.compare(id.size()-part.size(), part.size(), part) == 0);
    };
    for (const auto& file : files) {
        if (*file.begin() == "gallery_starters.h") continue;
        for (auto line = file.begin()+1; line != file.end(); ++line) {
            const auto start = line->find_first_not_of(" \t");
            if (start == std::string_view::npos) continue;
            const auto call = line->substr(start);
            constexpr std::string_view textCall = "ui.text(";
            std::string_view argument;
            if (call.substr(0, textCall.size()) == textCall) {
                argument = call.substr(textCall.size());
            } else if (call.substr(0, 12) == "components::") {
                const auto args = call.find(", ");
                if (args == std::string_view::npos) continue;
                argument = call.substr(args+2);
            } else continue;
            if (argument.empty()) continue;
            const auto close = argument.find('"', 1);
            const bool matches = (!argument.empty() && argument.front() == '"' && close != std::string_view::npos &&
                                  endsWith(argument.substr(1,close-1))) ||
                (argument == "id)" && id.find(".anim.matrix.") != std::string::npos) ||
                (argument == "id + \".switch\")" && id.find(".setting.") != std::string::npos && endsWith("switch")) ||
                (argument == "scrollId)" && id.find(".page.body.scrollview.") != std::string::npos);
            if (!matches) continue;
            const auto code = declaration(line, file.end());
            if (!code.empty()) return "// apps/gallery/" + std::string(*file.begin()) + ":" +
                std::to_string(line-file.begin()) + "\n" + code + "\n";
        }
    }
    return {};
}

} // namespace gallery
