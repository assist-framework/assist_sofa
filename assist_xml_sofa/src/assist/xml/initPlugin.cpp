#include <assist/xml/XML_SofaRoot.h>
#include <assist/xml/XML_SofaParamsWrapper.h>
#include <assist/xml/XML_AssistSofaObject.h>

namespace assist::xml {

std::string compute_path_from_sofa_object(sofaplugin::AssistSofaObjectWrapper * sofa) {
    auto assist_root = dynamic_cast<sofaplugin::SofaRoot*>(sofa->getSofa()->getContext()->getRootContext());
    if (!assist_root) return sofa->getSofa()->getPathName();
    return XMLGetConnectablePathFactory::invoke(assist_root) + "." + sofa->getSofa()->getPathName();

}

std::string compute_path_from_sofa_data(sofaplugin::AssistSofaParamsWrapper * sofa) {
    return (sofa->getConnectableOwner()) ?
        XMLGetConnectablePathFactory::invoke(sofa->getConnectableOwner()) + "." + sofa->getName() : sofa->getName();

}

static core::BaseConnectable * getConnectableFromeAssistSofa(sofaplugin::AssistSofaObjectWrapper * obj,const std::string name) {
    for (auto c : obj->getConnectable()) {
        if (c->getName() == name) return c;
    }
    return NULL;
}

static core::BaseConnectable * getConnectableInSofaNode(sofa::simulation::Node * root,const std::string & path) {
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
        for (auto it=root->getDataFields().cbegin();it!=root->getDataFields().cend();it++) if ((*it)->getName() == token) return sofaplugin::toAssistData(*it);
//         for (auto it=root->getParams().cbegin();it!=root->getParams().cend();it++) if ((*it)->getName() == token) return *it;
//         for (auto it=root->getLinks().cbegin();it!=root->getLinks().cend();it++) if ((*it)->getName() == token) return *it;
//         for (auto it=root->getDataOuts().cbegin();it!=root->getDataOuts().cend();it++) if ((*it)->getName() == token) return *it;
    }
    else {
        // --- recherche objet ---
        auto& obj = root->object;
        for (unsigned i = 0; i < obj.size(); i++) {
            if (!obj[i]) continue;
            if (obj[i]->getClassName() == "RequiredPlugin") continue;

            if (obj[i]->getName() == token) {
                auto object = sofaplugin::toAssistObject(obj[i]);
                if (! object) return NULL;
                return getConnectableFromeAssistSofa(object,rest);
            }
        }

        // --- recherche node enfant ---
        auto& child = root->child;
        for (unsigned i = 0; i < child.size(); i++) {
            auto childNode = child[i].get();
            if (!childNode) continue;

            if (childNode->getName() == token) {
                return XMLGetConnectableFactory::invoke(childNode,rest);
            }
        }
    }

    return NULL;
}

static core::BaseConnectable * getConnectableInSofaRoot(sofaplugin::SofaRoot * root,const std::string & path) {
    if(path == root->d_accessor.getName()) return &root->d_accessor;
    return getConnectableInSofaNode(root->getSofaObject(),path);
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    XMLGetConnectablePathFactory::add<sofaplugin::AssistSofaParamsWrapper>(&compute_path_from_sofa_data);
    XMLGetConnectablePathFactory::add<sofaplugin::AssistSofaObjectWrapper>(&compute_path_from_sofa_object);

    XMLGetConnectableFactory::add<sofaplugin::SofaRoot>(&getConnectableInSofaRoot);
    XMLGetConnectableFactory::add<sofa::simulation::Node>(&getConnectableInSofaNode);
}


}
