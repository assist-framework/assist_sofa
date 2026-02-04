#include <assist/sofaplugin/SofaRoot.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofaplugin/SofaFactory.h>

namespace assist::sofaplugin {

int SofaRootClass = assist::core::RegisterObject()
.add_task<SofaRoot>(R"(* The `SofaRoot` component provides a bridge between the Assist framework
                 * and a SOFA simulation root node. It exposes access to the underlying
                 * SOFA scene, synchronizes names and state, and offers control utilities
                 * such as animation, stepping, and visitor execution. This component
                 * serves as the main entry point for integrating and managing SOFA
                 * simulations within an Assist graph.)");

static core::BaseConnectable * getConnectableInSofaRoot(SofaRoot * root,const std::string & path) {
    // --- normalisation : enlever les séparateurs initiaux ---
    std::string p = path;
    while (!p.empty() && (p[0] == '/' || p[0] == '.'))
        p.erase(p.begin());

    // --- découpe premier token ---
    size_t pos = std::min(
        p.find('.') == std::string::npos ? p.size() : p.find('.'),
        p.find('/') == std::string::npos ? p.size() : p.find('/')
    );

    std::string token = (pos == p.size()) ? p : p.substr(0, pos);
    std::string rest  = (pos == p.size()) ? "" : p.substr(pos + 1);

    // --- cas terminal : champ local ---
    if (rest.empty()) {
        for (auto it=root->getSofaObject()->getDataFields().cbegin();it!=root->getSofaObject()->getDataFields().cend();it++) if ((*it)->getName() == token) return toAssist(*it);
        for (auto it=root->getParams().cbegin();it!=root->getParams().cend();it++) if ((*it)->getName() == token) return *it;
        for (auto it=root->getLinks().cbegin();it!=root->getLinks().cend();it++) if ((*it)->getName() == token) return *it;
        for (auto it=root->getDataOuts().cbegin();it!=root->getDataOuts().cend();it++) if ((*it)->getName() == token) return *it;
    }
    else {
        // --- recherche objet ---
        auto& obj = root->getSofaObject()->object;
        for (unsigned i = 0; i < obj.size(); i++) {
            if (!obj[i]) continue;
            if (obj[i]->getClassName() == "RequiredPlugin") continue;

            if (obj[i]->getName() == token) {
                auto object = toAssist(obj[i].get());
                return object->getConnectable(rest);
            }
        }

        // --- recherche node enfant ---
        auto& child = root->getSofaObject()->child;
        for (unsigned i = 0; i < child.size(); i++) {
            auto childNode = dynamic_cast<AssistSofaNode*>(child[i].get());
            if (!childNode) continue;

            if (childNode->getName() == token) {
                return childNode->getConnectable(rest);
            }
        }
    }

    return NULL;

}

static bool connect_sofa_param(sofa::core::objectmodel::BaseData * sofa,void * to,const std::type_info & to_type) {
    auto * wrapper = toAssist(sofa);

    core::BaseDataLinkIn * in = core::helper::AbiCast::abi_dynamic_cast(to,to_type,typeid(core::BaseDataLinkIn));
    // if (auto link = <core::BaseConnectable::TConnectableContainer<core::BaseDataLinkIn*> >(to)) {

    // }

    return false;
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    core::BaseConnectable::GetConnectableFactory::add<SofaRoot>(&getConnectableInSofaRoot);
}

}
