#pragma once

#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/xml/XML_SofaParamsWrapper.h>
#include <assist/xml/XML_SofaRoot.h>

namespace assist::xml {


namespace XML_AssistNode {

//     bool load(sofaplugin::AssistSofaNode * node,TreeElement * parent) {

//         for (auto it=node->getSofaObject()->getDataFields().cbegin();it!=node->getSofaObject()->getDataFields().cend();it++) {
//             if (auto attr = parent->Attribute((*it)->getName())) {
//                 attr->bind(sofaplugin::toAssist(*it));
//             }
//         }

//         for (auto it=node->getSofaObject()->getDataAliases().cbegin();it!=node->getSofaObject()->getDataAliases().cend();it++) {
//             if (auto attr = parent->Attribute(it->first)) {
//                 attr->bind(sofaplugin::toAssist(it->second));
//             }
//         }

//         node->internalData().create<LoadedSofaValue>(parent);
//         parent->bind(node);

//         return true;
//     }

//     bool save(sofaplugin::AssistSofaNode * node,TreeElement * root) {
//         for (auto it=node->getSofaObject()->getDataFields().cbegin();it!=node->getSofaObject()->getDataFields().cend();it++) {
//             sofa::core::objectmodel::BaseData* data = *it;

//             auto wrapper = sofaplugin::toAssist(data);
//             if (!wrapper) continue;

//             if (wrapper->getLinked()) {
//                 if (data->getParent()) {
//                     root->writeAttribute(wrapper->getName(),data->getParent()->getLinkPath())->bind(wrapper);
//                 } else {
//                     std::string str_link = BaseConnectionLoading::getPath(wrapper->getLinked());
//                     root->writeAttribute(wrapper->getName(),str_link)->bind(wrapper);
//                 }
//             } else {
//                 auto save = wrapper->internalData().get<xml::SaveStatus>();
//                 if (!save) continue;
//                 std::ostringstream ss;
//                 if (save->save(wrapper,ss)) {
//                     root->writeAttribute(wrapper->getName(),ss.str())->bind(wrapper);
//                 }
//             }
//         }

// //        auto loaded = node->internalData().get<LoadedSofaValue>();
// //        if (loaded != NULL) {
// //            for (auto attr : loaded->getLoaded()->attributes()) {
// //                if (root->Attribute(attr->Value())) continue;

// //                root->writeAttribute(attr->Value(), attr->get())->bind(node); //reload unused xml values
// //            }
// //        }

//         for (unsigned i=0;i<node->getSofaObject()->object.size();i++) {
//             sofaplugin::BaseAssistSofaWrapper * assist = sofaplugin::toAssist(node->getSofaObject()->object[i]);
//             auto sofa = root->addChild(assist->getClassName());
//             XMLSaveFactory::invoke(assist,sofa);
//         }

//         for (unsigned i=0;i<node->getSofaObject()->child.size();i++) {
//             auto n = root->addChild("Node");
//             XMLSaveFactory::invoke(node->getSofaObject()->child[i].get(),n);
//         }

//         root->bind(node);
//         return true;
//     }

//     static void initPlugin(void) __attribute__((constructor));
//     static void initPlugin(void) {
//         XMLLoadFactory::add<sofaplugin::AssistSofaNode>(&load);
//         XMLSaveFactory::add<sofaplugin::AssistSofaNode>(&save);
//     }

}

}
