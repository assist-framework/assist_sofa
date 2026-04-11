#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/core/model/Context.h>
#include <sofa/simulation/Node.h>
#include <sofa/simulation/UpdateLinksVisitor.h>
#include <assist/sofaplugin/AssistSofaObject.h>

namespace assist::sofaplugin {

class AssistSofaNodeWrapper :  public virtual core::BaseConnectableOwner, public core::InternalDataOwner, public virtual core::ParamsContainer {
public:

    Params<bool> d_test;

    // typedef boost::intrusive_ptr<AssistSofaNode> SPtr;
// //    typedef sofa::simulation::graph::DAGNode::SPtr SPtr;

    AssistSofaNodeWrapper(sofa::simulation::Node * node)
    : m_node(node)
    , d_test(_init("test","ceci est un test"))
    , m_internalData(this) {}

//     AssistSofaNode(std::string const& name)
//     : m_internalData(this) {
//         setName(name);
//     }

    core::InternalDataContainer & internalData() override { return m_internalData; }

// //    void doExecuteVisitor(sofa::simulation::Visitor* action, bool precomputedOrder) override {
// //        m_root->d_visitor.notify_event(action,SofaVisitorEvent::EVENT_START);
// //        sofa::simulation::graph::DAGNode::doExecuteVisitor(action,precomputedOrder);
// //        m_root->d_visitor.notify_event(action,SofaVisitorEvent::EVENT_END);
// //    }

//     const char * getName() const { return sofa::simulation::Node::getName().c_str(); }

//     const std::string getPath() const {
//         return getContext()->getRootContext()->getName() + "." + getPathName();
//     }

    sofa::simulation::Node * getSofaObject() const { return m_node; }

    const char * getName() const { return m_node->getName().c_str(); }

    core::ContainerContext * getContainerContext() const override {
        if (auto ctx = dynamic_cast<SofaRoot*>(m_node->getContext()->getRootContext())) return ctx->getContainerContext();
        return core::Context::getRootContext();
    }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

//     bool doAddObject(sofa::core::objectmodel::BaseObject::SPtr obj,  sofa::core::objectmodel::TypeOfInsertion insertionLocation = sofa::core::objectmodel::TypeOfInsertion::AtEnd) override {

//         return sofa::simulation::Node::doAddObject(obj,insertionLocation);
//     }


//     void customAddChild(sofa::core::objectmodel::BaseNode::SPtr base_node) {
//         auto node = sofa::core::objectmodel::SPtr_dynamic_cast<sofa::simulation::Node>(base_node);
//         if (! node) {
//             std::cerr << "Sofa: cannot add child that is not a simulation::Node" << std::endl;
//             return;
//         }

//         if (! sofa::core::objectmodel::SPtr_dynamic_cast<AssistSofaNode>(node)) {
//             auto new_node = AssistSofaNode::SPtr(new AssistSofaNode());

//             while (node->object.size()) { new_node->moveObject(node->object[0]); }
//             while (node->child.size()) { new_node->moveChild(node->child[0]); }

//             sofa::core::objectmodel::BaseObjectDescription desc;
//             for (auto it=node->getDataFields().cbegin();it!=node->getDataFields().cend();it++) {
//                 desc.setAttribute((*it)->getName(),(*it)->getValueString());
//             }

//             new_node->parse(&desc);
//             sofa::simulation::Node::addChild(new_node);
//         } else {
//             sofa::simulation::Node::addChild(node);
//         }
//     }

//     core::BaseConnectable * getConnectable(const std::string & path) {
//         size_t pos = std::min(
//             path.find('.') == std::string::npos ? path.size() : path.find('.'),
//             path.find('/') == std::string::npos ? path.size() : path.find('/')
//         );

//         std::string token = (pos == path.size()) ? path : path.substr(0, pos);
//         std::string rest  = (pos == path.size()) ? ""   : path.substr(pos + 1);

//         if (rest.empty()) {
//             for (auto it=getSofaObject()->getDataFields().cbegin();it!=getSofaObject()->getDataFields().cend();it++) if ((*it)->getName() == token) return toAssist(*it);
//         } else {
//             auto& obj = getSofaObject()->object;
//             for (unsigned i = 0; i < obj.size(); i++) {
//                 if (!obj[i]) continue;
//                 if (obj[i]->getClassName() == "RequiredPlugin") continue;

//                 if (obj[i]->getName() == token) {
//                     auto object = toAssist(obj[i].get());
//                     return object->getConnectable(rest);
//                 }
//             }

//             auto& child = getSofaObject()->child;
//             for (unsigned i = 0; i < child.size(); i++) {
//                 auto childNode = dynamic_cast<AssistSofaNode*>(child[i].get());
//                 if (!childNode) continue;

//                 if (childNode->getName() == token) {
//                     return childNode->getConnectable(rest);
//                 }
//             }
//         }

//         return NULL;
//     }

    Iterable<core::Connection> getConnections() const {
        auto res = core::makeMultiIterable<core::Connection>();

        for (unsigned i=0;i<m_node->object.size();i++) {
            auto assist = toAssistObject(this->getSofaObject()->object[i]);
            if (assist == NULL) continue;
            auto c_child = assist->getConnections();
            if (!c_child.empty()) res.add(c_child);
        }

        for (unsigned i=0;i<m_node->child.size();i++) {
            auto assist = toAssistNode(this->getSofaObject()->child[i]);
            if (assist == NULL) continue;
            auto c_child = assist->getConnections();
            if (!c_child.empty()) res.add(c_child);
        }

        return res;
    }

    bool isChild(core::BaseConnectableOwner * o) {
        if (o == this) return true;

        for (unsigned i=0;i<this->getSofaObject()->object.size();i++) {
            auto assist = toAssistObject(this->getSofaObject()->object[i].get());
            if (assist == NULL) continue;
            if (assist->isChild(o)) return true;
        }

        for (unsigned i=0;i<this->getSofaObject()->child.size();i++) {
            auto assist = toAssistNode(this->getSofaObject()->child[i].get());
            if (assist == NULL) continue;
            if (assist->isChild(o)) return true;
        }

        return false;
    }


private:
    sofa::simulation::Node * m_node;
    core::InternalDataContainer m_internalData;

};


class AssistSofaNodeOwner :  public virtual core::BaseConnectableOwner, public core::InternalDataOwner, public virtual core::ParamsContainer, public virtual sofa::simulation::Node {
public:

    AssistSofaNodeOwner()
    : m_internalData(this)
    , m_sofa_ownership(this){}

//     AssistSofaNode(std::string const& name)
//     : m_internalData(this) {
//         setName(name);
//     }

    core::InternalDataContainer & internalData() override { return m_internalData; }

// //    void doExecuteVisitor(sofa::simulation::Visitor* action, bool precomputedOrder) override {
// //        m_root->d_visitor.notify_event(action,SofaVisitorEvent::EVENT_START);
// //        sofa::simulation::graph::DAGNode::doExecuteVisitor(action,precomputedOrder);
// //        m_root->d_visitor.notify_event(action,SofaVisitorEvent::EVENT_END);
// //    }

//     const char * getName() const { return sofa::simulation::Node::getName().c_str(); }

//     const std::string getPath() const {
//         return getContext()->getRootContext()->getName() + "." + getPathName();
//     }

    sofa::simulation::Node * getSofaObject() const { return (sofa::simulation::Node *) this; }

    const char * getName() const { return sofa::simulation::Node::getName().c_str(); }

    core::ContainerContext * getContainerContext() const override {
        if (auto ctx = dynamic_cast<SofaRoot*>(getContext()->getRootContext())) return ctx->getContainerContext();
        return core::Context::getRootContext();
    }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

//     bool doAddObject(sofa::core::objectmodel::BaseObject::SPtr obj,  sofa::core::objectmodel::TypeOfInsertion insertionLocation = sofa::core::objectmodel::TypeOfInsertion::AtEnd) override {

//         return sofa::simulation::Node::doAddObject(obj,insertionLocation);
//     }


//     void customAddChild(sofa::core::objectmodel::BaseNode::SPtr base_node) {
//         auto node = sofa::core::objectmodel::SPtr_dynamic_cast<sofa::simulation::Node>(base_node);
//         if (! node) {
//             std::cerr << "Sofa: cannot add child that is not a simulation::Node" << std::endl;
//             return;
//         }

//         if (! sofa::core::objectmodel::SPtr_dynamic_cast<AssistSofaNode>(node)) {
//             auto new_node = AssistSofaNode::SPtr(new AssistSofaNode());

//             while (node->object.size()) { new_node->moveObject(node->object[0]); }
//             while (node->child.size()) { new_node->moveChild(node->child[0]); }

//             sofa::core::objectmodel::BaseObjectDescription desc;
//             for (auto it=node->getDataFields().cbegin();it!=node->getDataFields().cend();it++) {
//                 desc.setAttribute((*it)->getName(),(*it)->getValueString());
//             }

//             new_node->parse(&desc);
//             sofa::simulation::Node::addChild(new_node);
//         } else {
//             sofa::simulation::Node::addChild(node);
//         }
//     }

//     core::BaseConnectable * getConnectable(const std::string & path) {
//         size_t pos = std::min(
//             path.find('.') == std::string::npos ? path.size() : path.find('.'),
//             path.find('/') == std::string::npos ? path.size() : path.find('/')
//         );

//         std::string token = (pos == path.size()) ? path : path.substr(0, pos);
//         std::string rest  = (pos == path.size()) ? ""   : path.substr(pos + 1);

//         if (rest.empty()) {
//             for (auto it=getSofaObject()->getDataFields().cbegin();it!=getSofaObject()->getDataFields().cend();it++) if ((*it)->getName() == token) return toAssist(*it);
//         } else {
//             auto& obj = getSofaObject()->object;
//             for (unsigned i = 0; i < obj.size(); i++) {
//                 if (!obj[i]) continue;
//                 if (obj[i]->getClassName() == "RequiredPlugin") continue;

//                 if (obj[i]->getName() == token) {
//                     auto object = toAssist(obj[i].get());
//                     return object->getConnectable(rest);
//                 }
//             }

//             auto& child = getSofaObject()->child;
//             for (unsigned i = 0; i < child.size(); i++) {
//                 auto childNode = dynamic_cast<AssistSofaNode*>(child[i].get());
//                 if (!childNode) continue;

//                 if (childNode->getName() == token) {
//                     return childNode->getConnectable(rest);
//                 }
//             }
//         }

//         return NULL;
//     }

    Iterable<core::Connection> getConnections() const {
        auto res = core::makeMultiIterable<core::Connection>();

        for (unsigned i=0;i<object.size();i++) {
            auto assist = toAssistObject(this->getSofaObject()->object[i]);
            if (assist == NULL) continue;
            auto c_child = assist->getConnections();
            if (!c_child.empty()) res.add(c_child);
        }

        for (unsigned i=0;i<child.size();i++) {
            auto assist = toAssistNode(this->getSofaObject()->child[i]);
            if (assist == NULL) continue;
            auto c_child = assist->getConnections();
            if (!c_child.empty()) res.add(c_child);
        }

        return res;
    }

    bool isChild(core::BaseConnectableOwner * o) {
        if (o == this) return true;

        for (unsigned i=0;i<this->getSofaObject()->object.size();i++) {
            auto assist = toAssistObject(this->getSofaObject()->object[i].get());
            if (assist == NULL) continue;
            if (assist->isChild(o)) return true;
        }

        for (unsigned i=0;i<this->getSofaObject()->child.size();i++) {
            auto assist = toAssistNode(this->getSofaObject()->child[i].get());
            if (assist == NULL) continue;
            if (assist->isChild(o)) return true;
        }

        return false;
    }


private:
    core::InternalDataContainer m_internalData;
    sofa::simulation::Node::SPtr m_sofa_ownership;
};



}

