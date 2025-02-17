#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>
#include <assist/core/model/links/Params.h>

#include <assist/core/Context.h>
#include <assist/sofaplugin/SofaSimulation.h>
#include <assist/sofaplugin/SofaDataWrapper.h>

namespace assist::sofaplugin {

class SofaObject : public core::BaseNode, public sofa::core::objectmodel::DDGNode {
private:
    sofa::core::objectmodel::BaseObject::SPtr m_sofa_reference;
    sofa::core::objectmodel::BaseObject* m_sofa_pointer;

public:
    typedef std::shared_ptr<SofaObject> SPtr;
    typedef std::weak_ptr<SofaObject> WPtr;

    SofaObject(sofa::core::objectmodel::BaseObject * obj)
    : BaseNode()
//    , d_sofa_object(initLink(&d_sofa_object,"root","root of sofa"), this)
    , m_deleting(false)
    , m_shared_loaded(NULL) {
        bool take_reference = obj->getContext() == sofa::core::objectmodel::Context::getDefault();

        m_from_sofa = false;
        if (take_reference) {
            m_sofa_reference = obj;
            m_sofa_pointer = NULL;
        } else {
            m_sofa_reference = NULL;
            m_sofa_pointer = obj;
//            m_from_sofa = true;
        }

        unregisterParameter(&d_name);
        unregisterParameter(&d_printLog);

        for (auto it=getSofaObject()->getDataFields().cbegin();it!=getSofaObject()->getDataFields().cend();it++) {
            auto data = *it;
            addParams(data);
        }

//        for (auto it=getSofaObject()->getLinks().cbegin();it!=getSofaObject()->getLinks().cend();it++) {
//            auto link = *it;
//            addLink(link);
//        }
    }

    void init() {
        sofa::core::objectmodel::DDGNode::addInput(&getSofaObject()->name);
    }

    void setAssistContext(BaseDataSofaContext * ctx) {
        if (ctx) setGroup(ctx->getSofaId());
        else setGroup(0);
    }

    void setFromSofa() {
        m_from_sofa = true; // no svae
//        updateId();
    }

    virtual ~SofaObject() {
        m_deleting = true; // start delete from assist
        m_assist_params.clear();
    }

    inline size_t getSofaId() const {
        if (m_from_sofa){
            std::size_t id = std::hash<std::string>{}(getSofaObject()->getName());
            if (auto ctx = getAssistContext())
                id += ctx->getSofaId();

            if (core::Context::getRootContext()->isFreeId(id)) return id;
        }

        return BaseNode::getId();
    }


    BaseDataSofaContext * getAssistContext() const {
        if (getSofaObject()->getContext()==NULL) return NULL;
        else return BaseDataSofaContext::getAssistContext(getSofaObject()->getContext());
    }


    /// Notify links that the DGNode has been modified
    void notifyEndEdit() override {
        setAssistName(getSofaObject());
    }

    void updateId() {
        core::Context::getRootContext()->setId(this,getSofaId());
    }

    void setGroup(size_t g) override {
        if (g == getGroupId()) return;

        BaseNode::setGroup(g);

        auto parent = core::Context::getRootContext()->getNode(g).lock();
        if (parent) {
            if (auto ctx = dynamic_cast<BaseDataSofaContext*>(parent.get())) {
                sofa::simulation::Node * sofa_ctx = dynamic_cast<sofa::simulation::Node *>(ctx->getRoot());
                sofa::simulation::Node * pin_ctx = dynamic_cast<sofa::simulation::Node *>(getSofaObject()->getContext());
                if (sofa_ctx != pin_ctx) {
                    sofa_ctx->addObject(getSofaObject());
                    releaseReference();
                }
                notifyEndEdit();
                return;
            }
        }
        if (auto root = getSofaObject()->getContext()) {
            takeReference();
            root->removeObject(getSofaObject());
        }
        notifyEndEdit();
    }

    // const std::type_info& getTypeInfo() const override {
    //     return typeid(*getSofaObject());
    // }

    bool canCast(const std::type_info & info) const override {
        if (core::BaseNode::canCast(info)) return true;
        return core::helper::AbiCast::can_dynamic_cast(typeid(*getSofaObject()),info);
    }

    void * cast(const std::type_info & info) override {
        if (auto *res  = core::BaseNode::cast(info)) return res;
        return core::helper::AbiCast::abi_dynamic_cast(getSofaObject(),typeid(sofa::core::objectmodel::BaseObject),info);
    }

    //Should never happen
    void update() override { std::cout << "UPDATE IS CALLED in SofaObject" << std::endl; }

    //This function will be called when sofa delete the component
    void doDelInput(DDGNode* n) override {
        sofa::core::objectmodel::DDGNode::doDelInput(n);

        //We need to check that it was not initiated by assist
        if (m_deleting) return;
        if (n == &getSofaObject()->name) {
            //If it was deleted in sofa we delete it in assist
            core::Context::getRootContext()->delNode(this);
        }
    }

    sofa::core::objectmodel::BaseObject * getSofaObject() const {
        if (m_sofa_pointer) return m_sofa_pointer;
        return m_sofa_reference.get();
    }

    void addParams(sofa::core::objectmodel::BaseData * data) {
        // SofaParamsWrapper::SPtr dataout(new SofaParamsWrapper(this,data));
        // m_assist_params.insert(dataout);
    }

//    void addLink(sofa::core::objectmodel::BaseLink * link) {
//        SofaLinkWrapper::SPtr datalink(new SofaLinkWrapper(this,link));
//        m_assist_links.insert(datalink);
//    }


    sofa::core::objectmodel::BaseData * getSofaData(const std::string & name) {
        for (auto it=getSofaObject()->getDataFields().cbegin();it!=getSofaObject()->getDataFields().cend();it++) {
            sofa::core::objectmodel::BaseData * data = (*it);

            if (data->getName() == name) return data;
        }
        return NULL;
    }

    sofa::core::objectmodel::BaseLink * getSofaLink(const std::string & name) {
        for (auto it=getSofaObject()->getLinks().cbegin();it!=getSofaObject()->getLinks().cend();it++) {
            sofa::core::objectmodel::BaseLink * link = (*it);

            if (link->getName() == name) return link;
        }
        return NULL;
    }

    void setAttribute(const std::string & name, const std::string & value) override {
        for (auto it = getParams().cbegin(); it != getParams().cend(); it++) {
            auto data = *it;

            if (data->getName() == name) {
                data->setValueString(value.c_str());
                return;
            }
        }

        if (setSofaParam(name,value)) return;
//        if (setSofaLink(name,value)) return;

//        serr << "Error data = '" << name << "' does not exist nor in sofa nor in assist" << sendl;
    }

    bool setSofaParam(const std::string & name, const std::string & value) {
        //If it's not a known parameter seach in sofa
        auto * data = getSofaData(name);
        if (data == NULL) return false;

        data->read(value);
        return true;
    }

    bool isFromSofa() { return m_from_sofa; }

    inline void save_object(core::helper::TreeElement::SPtr node) override {
//        if (isFromSofa()) return;
//        core::TaskNode::save_object(component);

        assist::core::helper::TreeElement::SPtr component = assist::core::helper::TreeElement::create(getClassName());

        if (getAssistContext() == NULL && getGroupId()!=0) {
            component->setAttribute("group",getGroupId());
        }

        //Do output links
        for (auto itd=getParams().cbegin();itd!=getParams().cend();itd++) {
            auto d = (*itd);
            d->save(component);
            d->save_connection(component);
        }

        //Do input links
        for (auto itd=getInputLinks().cbegin();itd!=getInputLinks().cend();itd++) {
            auto d = (*itd);
            d->save_connection(component);
        }

        //Do output links
        for (auto itd=getOutputLinks().cbegin();itd!=getOutputLinks().cend();itd++) {
            auto d = (*itd);
            d->save_connection(component);
        }

        //Do output links
        for (auto itd=getInOutputLinks().cbegin();itd!=getInOutputLinks().cend();itd++) {
            auto d = (*itd);
            d->save_connection(component);
        }

        //Do output links
        for (auto itd=getDataListInput().cbegin();itd!=getDataListInput().cend();itd++) {
            auto d = (*itd);
            d->save_connection(component);
        }

        //Do output links
        for (auto itd=getInputSignals().cbegin();itd!=getInputSignals().cend();itd++) {
            auto d = (*itd);
            d->save_connection(component);
        }

        //Do output links
        // for (auto itd=getOutputSignals().cbegin();itd!=getOutputSignals().cend();itd++) {
        //     auto d = (*itd);
        //     d->save_connection(component);
        // }

        if (!isFromSofa() || component->childs().size() || component->attributes().size()) {
            component->setAttribute("id",getId());
            node->insertEndChild(component);
        }
    }

//    void save_sofa_connection(core::helper::TreeElement::SPtr node) {
//        assist::core::helper::TreeElement::SPtr component = assist::core::helper::TreeElement::create(getClassName());

//        if (getAssistContext() == NULL && getGroupId()!=0) {
//            component->setAttribute("group",getGroupId());
//        }

//        //Do output links
//        for (auto itd=getParams().cbegin();itd!=getParams().cend();itd++) {
//            auto d = (*itd);
//            d->save(component);
//            d->save_connection(component);
//        }

//        //Do input links
//        for (auto itd=getInputLinks().cbegin();itd!=getInputLinks().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        //Do output links
//        for (auto itd=getOutputLinks().cbegin();itd!=getOutputLinks().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        //Do output links
//        for (auto itd=getInOutputLinks().cbegin();itd!=getInOutputLinks().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        //Do output links
//        for (auto itd=getDataListInput().cbegin();itd!=getDataListInput().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        //Do output links
//        for (auto itd=getInputSignals().cbegin();itd!=getInputSignals().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        //Do output links
//        for (auto itd=getOutputSignals().cbegin();itd!=getOutputSignals().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        if (component->childs().size() || component->attributes().size()) {
//            component->setAttribute("id",getId());
//            node->insertEndChild(component);
//        }
//    }

    const std::type_info& getTypeInfo() const override {
        return typeid(*this);
    }

    void load_object(core::helper::TreeElement::SPtr node) override {
        for (auto it=node->attributes().cbegin();it!=node->attributes().cend();it++) {
            if (it->first == "classname") continue;
            else if (it->first == "template") continue;
            else if (it->first == "id") continue;
            else setAttribute(it->first,it->second);
        }
    }

    core::BaseConnectable * getConnectable(const std::string & name, const std::string & /*type*/) override {
        if (auto l = getParam(name).lock()) return l.get();
        return NULL;
    }

private://must be defined befor dataout
//    std::set<SofaLink::SPtr> m_sofa_link;
    std::set<SofaParamsWrapper::SPtr> m_assist_params;
//    std::set<SofaLinkWrapper::SPtr> m_assist_links;

//    std::set<SofaDataLinkIn::SPtr> m_assist_linkin;
    bool m_deleting,m_from_sofa;

    core::helper::TreeElement::SPtr m_shared_loaded;

    void releaseReference() {
        if (m_sofa_pointer) return;

        m_sofa_pointer = m_sofa_reference.get();
        m_sofa_reference = NULL;

        setAssistName(getSofaObject());
    }

    void takeReference() {
        if (m_sofa_pointer == NULL) return;

        m_sofa_reference = m_sofa_pointer;
        m_sofa_pointer = NULL;

        setAssistName(getSofaObject());
    }

    void setAssistName(sofa::core::objectmodel::BaseObject * sofa) {
        d_name.setValue(sofa->getName());

        if (m_shared_loaded) {
            m_shared_loaded->setAttribute("name",this->getName());
        }

        updateId();
    }

    void setup() override {
        m_className = core::helper::NameDecoder::decodeClassName(typeid(*getSofaObject()));
        m_templateName = core::helper::NameDecoder::decodeTemplateName(typeid(*getSofaObject()));
        m_namespaceName = core::helper::NameDecoder::decodeNamespaceName(typeid(*getSofaObject()));
        setName(getSofaObject()->getName());
    }


};

}
