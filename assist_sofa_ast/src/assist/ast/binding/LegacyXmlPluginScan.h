#pragma once
#include <regex>
#include <set>
#include <string>
#include <vector>

namespace assist::ast::legacy_xml {

inline std::vector<std::string> requiredSofaPlugins(const std::string& source) {
    // XML comments are not dependencies, even when they mention RequiredPlugin.
    // Strip comments in linear time before applying the tag expression.
    std::string active;
    active.reserve(source.size());
    std::size_t cursor = 0;
    while (cursor < source.size()) {
        const auto opening = source.find("<!--", cursor);
        if (opening == std::string::npos) {
            active.append(source, cursor, std::string::npos);
            break;
        }
        active.append(source, cursor, opening - cursor);
        const auto closing = source.find("-->", opening + 4);
        if (closing == std::string::npos)
            break; // Malformed unclosed comment: never preload its contents.
        cursor = closing + 3;
    }

    static const std::regex required(
        R"assist(<RequiredPlugin\b[^>]*\b(?:pluginName|plugin|name)\s*=\s*['"]([^'"]+)['"])assist");
    std::vector<std::string> plugins;
    std::set<std::string> seen;
    for (std::sregex_iterator it(active.begin(), active.end(), required), end; it != end; ++it) {
        const std::string plugin = (*it)[1].str();
        if ((plugin.rfind("Sofa", 0) == 0 || plugin == "CSparseSolvers") && seen.insert(plugin).second)
            plugins.push_back(plugin);
    }
    return plugins;
}

} // namespace assist::ast::legacy_xml
