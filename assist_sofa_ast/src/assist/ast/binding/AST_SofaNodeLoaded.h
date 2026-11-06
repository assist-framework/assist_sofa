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
            if (name == "template" || !attribute) continue;
            m_loaded[name] = attribute->getValue();
            // Preserve full AST metadata, particularly ~connection paths:
            // getValue() alone cannot reconstruct a linked SOFA Data field.
            m_originalAttributes.emplace(
                name, std::dynamic_pointer_cast<AstAttribute>(attribute->clone()));
        }
    }

    std::string m_originalClassName;
    std::unordered_map<std::string, std::string> m_loaded;
    std::unordered_map<std::string, AstAttribute::SPtr> m_originalAttributes;
};

} // namespace assist::ast::AST_BaseAssistSofaWrapper
