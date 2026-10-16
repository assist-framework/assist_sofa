#pragma once

#include <assist/ast/AstElement.h>
#include <assist/core/model/InternalData.h>

#include <string>
#include <unordered_map>

namespace assist::ast::AST_BaseAssistSofaWrapper {

// Source attributes and class spelling must survive the runtime SOFA factory's
// alias resolution. Both AST load and AST save use this same InternalData type.
class SofaNodeLoaded : public core::InternalData {
public:
    explicit SofaNodeLoaded(AstNodeElement* element)
        : m_originalClassName(element->getClassName()) {
        for (const auto& [name, attribute] : element->getAttributes()) {
            if (name == "template") continue;
            m_loaded[name] = attribute->getValue();
        }
    }

    std::string m_originalClassName;
    std::unordered_map<std::string, std::string> m_loaded;
};

} // namespace assist::ast::AST_BaseAssistSofaWrapper
