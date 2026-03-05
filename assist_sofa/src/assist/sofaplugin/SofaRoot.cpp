#include <assist/sofaplugin/SofaRoot.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/AssistSofaNode.h>

namespace assist::sofaplugin {

BaseAssistSofaWrapper * SofaRoot::toAssist(sofa::core::objectmodel::BaseObject * obj) {
    if (obj == NULL) return NULL;

    auto res = dynamic_cast<BaseAssistInSofaObject *>(obj);
    if (res) return res;


    sofaplugin::SofaRoot * root = dynamic_cast<sofaplugin::SofaRoot *>(obj->getContext()->getRootContext());
    auto it = root->m_objects_wrapper.find(obj);
    if (it == root->m_objects_wrapper.cend()) {
        std::shared_ptr<BaseAssistSofaWrapper> res(new SofaObject(obj));
        root->m_objects_wrapper[obj] = res;
        return res.get();
    }
    return it->second.get();

    // auto & slaves = obj->getSlaves();
    // for (auto it=slaves.cbegin();it!=slaves.cend();it++) {
    //     if (auto res = dynamic_cast<BaseAssistSofaWrapper*>((*it).get())) {
    //         return res;
    //     }
    // }

    // SofaObject * new_obj = new SofaObject(obj);
    // obj->addSlave(new_obj);
    // return new_obj;
}

SofaParamsWrapper * SofaRoot::toAssist(sofa::core::objectmodel::BaseData * data) {
    for (auto it=data->getOutputs().cbegin();it!=data->getOutputs().cend();it++) {
        if (auto res = dynamic_cast<SofaParamsWrapper*>(*it)) {
            return res;
        }
    }

    auto owner = data->getOwner();
    if (!owner) return new SofaParamsWrapper(NULL,data);;

    auto base = owner->toBaseObject();
    if (!base) return new SofaParamsWrapper(NULL,data);;

    auto context = base->getContext();
    if (!context) return new SofaParamsWrapper(NULL,data);;

    auto sofa_root = context->getRootContext();
    if (!sofa_root) return new SofaParamsWrapper(NULL,data);;

    auto assist_root = dynamic_cast<SofaRoot*>(sofa_root);
    if (!assist_root) return new SofaParamsWrapper(NULL,data);

    SofaParamsWrapper * assist_id = new SofaParamsWrapper(assist_root,data);
    return assist_id;
}

AssistSofaNode * SofaRoot::toAssist(sofa::simulation::Node * obj) {
    sofaplugin::SofaRoot * root = dynamic_cast<sofaplugin::SofaRoot *>(obj->getRootContext());
    auto it = root->m_nodes_wrapper.find(obj);
    if (it == root->m_nodes_wrapper.cend()) {
        std::shared_ptr<AssistSofaNode> res(new AssistSofaNode(obj));
        root->m_nodes_wrapper[obj] = res;
        return res.get();
    }
    return it->second.get();
}

void SofaRoot::onBeginAddChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) {
    child->addListener(this);
}

void SofaRoot::onBeginRemoveChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) {
    child->removeListener(this);
}

void SofaRoot::onBeginAddObject(Node */*parent*/,sofa::core::objectmodel::BaseObject *object) {
    if (BaseAssistInSofaObject * res = dynamic_cast<BaseAssistInSofaObject *>(object)) {
        res->object_added_in_sofa();
    }
}

void SofaRoot::onBeginRemoveObject(Node */*parent*/, sofa::core::objectmodel::BaseObject */*object*/) {

}


int SofaRootClass = assist::core::RegisterObject()
.add_task<SofaRoot>(R"(* The `SofaRoot` component provides a bridge between the Assist framework
                 * and a SOFA simulation root node. It exposes access to the underlying
                 * SOFA scene, synchronizes names and state, and offers control utilities
                 * such as animation, stepping, and visitor execution. This component
                 * serves as the main entry point for integrating and managing SOFA
                 * simulations within an Assist graph.)");

static core::BaseConnectable * getConnectableInSofa(sofa::simulation::Node * root,const std::string & path) {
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
        for (auto it=root->getDataFields().cbegin();it!=root->getDataFields().cend();it++) if ((*it)->getName() == token) return toAssist(*it);
        // for (auto it=root->getParams().cbegin();it!=root->getParams().cend();it++) if ((*it)->getName() == token) return *it;
        // for (auto it=root->getLinks().cbegin();it!=root->getLinks().cend();it++) if ((*it)->getName() == token) return *it;
        // for (auto it=root->getDataOuts().cbegin();it!=root->getDataOuts().cend();it++) if ((*it)->getName() == token) return *it;
    }
    else {
        // --- recherche objet ---
        auto& obj = root->object;
        for (unsigned i = 0; i < obj.size(); i++) {
            if (!obj[i]) continue;
            if (obj[i]->getClassName() == "RequiredPlugin") continue;

            if (obj[i]->getName() == token) {
                auto object = toAssist(obj[i].get());
                if (! object) return NULL;
                return object->getConnectable(rest);
            }
        }

        // --- recherche node enfant ---
        auto& child = root->child;
        for (unsigned i = 0; i < child.size(); i++) {
            auto childNode = child[i].get();
            if (!childNode) continue;

            if (childNode->getName() == token) {
                return getConnectableInSofa(childNode,rest);
            }
        }
    }

    return NULL;

}


static core::BaseConnectable * getConnectableInSofaRoot(SofaRoot * root,const std::string & path) {
    return getConnectableInSofa(root->getSofaObject(),path);
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    core::BaseConnectable::GetConnectableFactory::add<SofaRoot>(&getConnectableInSofaRoot);
}

}
