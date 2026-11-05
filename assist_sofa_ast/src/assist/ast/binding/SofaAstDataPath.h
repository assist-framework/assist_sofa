#pragma once

#include <string>
#include <vector>
#include <utility>

namespace assist::ast::sofa_data_path {

// Current TS writes "./Node/Object.data" for an exported internal SOFA pin;
// the AstAttribute key is "/Node/Object.data" (leading '.' belongs to DSL).
// The deprecated sofa__Node__Object__data spelling is import-only.
// A one-element legacy attribute (sofa__data) addresses a root-owned Data.
inline bool isCanonicalPath(const std::string& name) {
    return name.size() > 1 && name.front() == '/';
}

inline bool isQualified(const std::string& name) {
    return name.rfind("sofa__", 0) == 0;
}

// An XML document traditionally declares <Node name="root">, whereas an
// embedded fragment may declare a real child <Node name="test">. Never create
// a duplicate SOFA root for the former and never flatten the latter.
inline bool isLegacyDocumentRootName(const std::string& name,
                                     const std::string& actualRootName) {
    return name.empty() || name == "root" || name == "Root"
        || (!actualRootName.empty() && name == actualRootName);
}

// Old TS/ASSIST connections sometimes spell out the SOFA document root
// before the actual child path: root/BodyA/mstateA.position or
// root.BodyA.mstateA.position. The current AST graph already *is* that root.
// Only remove a complete first path segment, never an arbitrary substring.
inline std::string stripLegacyRootPrefix(const std::string& path,
                                         const std::string& actualRootName) {
    const auto sep = path.find_first_of("./");
    if (sep == std::string::npos || sep == 0 || sep + 1 >= path.size())
        return path;
    const auto first = path.substr(0, sep);
    if (!isLegacyDocumentRootName(first, actualRootName))
        return path;
    return path.substr(sep + 1);
}

// Temporary import-only recognition of old deep-path SofaRoot attribute keys.
// Explicitly never use this when writing new scene files.
inline bool isLegacyDeepAttribute(const std::string& name) {
    return !isQualified(name) && name.find_first_of("./") != std::string::npos;
}

inline std::string decode(const std::string& qualified) {
    if (!isQualified(qualified)) return {};
    const std::string raw = qualified.substr(6);
    if (raw.empty()) return {};
    std::vector<std::string> segments;
    std::size_t start = 0;
    for (;;) {
        const auto pos = raw.find("__", start);
        std::string part = raw.substr(start, pos == std::string::npos
                                               ? pos : pos - start);
        if (part.empty()) return {}; // invalid delimiter or empty name
        segments.push_back(std::move(part));
        if (pos == std::string::npos) break;
        start = pos + 2;
    }
    if (segments.size() == 1) return segments.front(); // SofaRoot Data
    std::string path = "/";
    for (std::size_t i = 0; i + 1 < segments.size(); ++i) {
        if (i) path += '/';
        path += segments[i];
    }
    path += '.';
    path += segments.back();
    return path;
}

} // namespace assist::ast::sofa_data_path
