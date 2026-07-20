#pragma once

#include <assist/core/model/Base.h>
#include <assist/treeio/TreeIOFactory.h>
#include <assist/sofa/gl/SofaRootDrawer.h>

namespace assist::treeio {

// bool load(sofaplugin::SofaDisplayFlag * flag, TreeElement::SPtr sofa_menu) {
//     // if (sofa_menu->Attribute("flags")) {
//     //     auto flags = getGLRenderingFrame()->getDisplayFlag();
//     //     auto sofa_flag = flags.get_or_create<SofaDisplayFlag>().get();

//     //     std::string flag;
//     //     sofa_menu->getAttribute("flags",flag);

//     //     std::stringstream ss_flags(flag);
//     //     ss_flags >> *sofa_flag;
//     // }

//     // if (sofa_menu->Attribute("height")) {
//     //     sofa_menu->getAttribute("height",m_height);
//     // }


//     return true;
// }

// bool save(sofaplugin::SofaDisplayFlag * flag,  TreeElement::SPtr menu) {
//     // auto sofa_menu = core::helper::TreeElement::create("SofaCustomGui");
//     // std::stringstream ss_flags;

//     // auto flags = getGLRenderingFrame()->getDisplayFlag();
//     // auto sofa_flag = flags.get_or_create<SofaDisplayFlag>().get();
//     // ss_flags << *sofa_flag;

//     // sofa_menu->setAttribute("flags",ss_flags.str());
//     // sofa_menu->setAttribute("height",m_height);

//     // menu->insertEndChild(sofa_menu);

//     return true;
// }

}
