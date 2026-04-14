#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/core/model/Context.h>
#include <sofa/simulation/Node.h>
#include <sofa/simulation/UpdateLinksVisitor.h>
#include <assist/sofaplugin/AssistSofaObject.h>

namespace assist::sofaplugin {

class AssistSofaContext : public core::BaseNodeContext, public core::BaseLocalTask, public core::SignalContainer {
public:

    class InternalSofaContext : public core::BaseNode, public sofa::simulation::Node {
    public:
        InternalSofaContext()
        : m_sofa_ownership(this){
            m_sofa_ownership->setName("Sofa");
        }

    private:
        sofa::simulation::Node::SPtr m_sofa_ownership;

        const std::type_info& getTypeInfo() const override { return typeid(*this); }

        Iterable<core::BaseConnectable> getConnectable() const override { return core::makeEmptyIterable<core::BaseConnectable>(); }
    };


    AssistSofaContext() {
        m_sofa.setContainerContext(this);
        d_name.beginEdit().update("sofa");
        d_name.endEdit();
        m_sofa.finalize();
    }

    template<class T,class... ARGS>
    T * add_sofa(const char * name,ARGS... args) {
        auto res = sofa::core::objectmodel::New<T>(args...);
        res->setName(name);
        m_sofa.addObject(res);
        return res.get();
    }

    template<class... ARGS>
    sofa::simulation::Node* add_node(const char* name, ARGS... args)
    {
        auto node = sofa::core::objectmodel::New<sofa::simulation::Node>(args...);
        node->setName(name);
        m_sofa.addChild(node);
        return node.get();
    }

    template<class T,class... ARGS>
    T * add_assist(const char * name,ARGS... args) {
        T * res = new T(args...);
        res->setContainerContext(this);
        res->setName(name);
        res->finalize();
        return res;
    }

    static const char * getDescription() { return R"md("Assist Context Sofa accepting sofa nodes")md"; }

    unsigned execID() override { return 0; }

    BaseConnectableOwner * getConnectableOwner() const override { return (BaseConnectableOwner *) this; }

    const char * getHelp() const override { return getDescription(); }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    const char * getName() const override { return assist::core::BaseNode::getName(); }

    bool isDynamicExport() override { return false; }

    void finalize() override {
        finalize_policy(this);
    }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return core::makeMultiIterable<core::BaseConnectable>()
                .add(getConnectableParams())
                .addTransform(m_proxy_input,[](const std::shared_ptr<core::InputProxy> & in) { return in->getConnectable(); })
                .addTransform(m_proxy_output,[](const std::shared_ptr<core::OutputProxy> & out) { return out->getConnectable(); })
                ;
    }

    Iterable<core::Connection> getConnections() const override {
        auto res = core::makeMultiIterable<core::Connection>();

        std::vector<core::Connection> connections;
        for (auto c : getConnectableParams()) {
            for (auto c_to : c->connectedTo()) {
                connections.push_back({c,c_to});
            }
        }

        if (!connections.empty())
            res.addContainer(std::move(connections));

        for (auto n : getNodes()) {
            auto it_child = n->getConnections();
            if (! it_child.empty()) res.add(std::move(it_child));
        }

        return res;
    }

    inline core::InputProxy * expose_input(core::BaseConnectable * c, const std::string & name = "") {
        if (auto p = findExportedAsInput(c)) return p;

        std::shared_ptr<core::InputProxy> res;
        if(name.empty()) res = std::make_shared<core::InputProxy>(c,this, makeUniqueProxyName(c->getName()));
        else res = std::make_shared<core::InputProxy>(c, this, makeUniqueProxyName(name));

        m_proxy_input.insert(res);
        return res.get();
    }

    inline core::OutputProxy * expose_output(core::BaseConnectable * c, const std::string & name = "") {
        if (auto p = findExportedAsOutput(c)) return p;

        std::shared_ptr<core::OutputProxy> res;
        if(name.empty()) res = std::make_shared<core::OutputProxy>(c, this, makeUniqueProxyName(c->getName()));
        else res = std::make_shared<core::OutputProxy>(c, this, makeUniqueProxyName(name));

        m_proxy_output.insert(res);
        return res.get();
    }

    template<class T>
    inline core::BaseMultiplexorLinkInputAccessor * create_multiplex_InputLink(const char * name, const std::list<std::variant<DataLinkIn<T>*, core::ConnectableData<T>*, DataListInput<T>* > > & links) {
        std::vector<core::InputProxy*> proxies;
        for (const auto& v : links) {
            std::visit([this,&proxies](auto* link) {
                if (auto p = expose_input(link)) {
                    proxies.push_back(p);
                }
            }, v);
        }

        std::shared_ptr<core::BaseMultiplexorLinkInputAccessor> res(new core::LinkInputMultiplexor(this,makeUniqueProxyName(name)));
        m_multiplex_link_inputs.insert(res);
        for (auto p : proxies) setProxyMultiplex(p,res.get());
        return res.get();
    }

    template<class T>
    inline core::BaseMultiplexorSignalInputAccessor * create_multiplex_InputSignal(const char * name, const std::list<std::variant<typename core::TaskInput_OnSignal<T>::Policy *, core::TaskInput_OnAnySignal::Policy* > > & links) {
        std::vector<core::InputProxy*> proxies;
        for (const auto& v : links) {
            std::visit([this,&proxies](auto* link) {
                if (auto p = expose_input(link)) {
                    proxies.push_back(p);
                }
            }, v);
        }

        std::shared_ptr<core::BaseMultiplexorSignalInputAccessor> res(new core::SignalInputMultiplexor(this,makeUniqueProxyName(name)));
        m_multiplex_signal_inputs.insert(res);
        for (auto p : proxies) setProxyMultiplex(p,res.get());
        return res.get();
    }

    inline core::BaseMultiplexorSignalInputAccessor * create_multiplex_InputAnySignal(const char * name, const std::list<core::TaskInput_OnAnySignal::Policy*> & links) {
        std::vector<core::InputProxy*> proxies;
        for (const auto& link : links) {
            if (auto p = expose_input(link)) {
                proxies.push_back(p);
            }
        }

        std::shared_ptr<core::BaseMultiplexorSignalInputAccessor> res(new core::SignalInputMultiplexor(this,makeUniqueProxyName(name)));
        m_multiplex_signal_inputs.insert(res);
        for (const auto& link : links) {
            res->addMultiplex(link);
//            p->setMultiplex(res.get());
        }
        return res.get();
    }

    template<class T>
    inline core::BaseMultiplexorLinkOutputAccessor * create_multiplex_OutputLink(const char * name, const std::list<DataLinkOut<T>*> & links) {
        std::vector<core::OutputProxy*> proxies;
        for (const auto& link : links) {
            if (auto p = expose_output(link)) {
                proxies.push_back(p);
            }
        }

        std::shared_ptr<core::BaseMultiplexorLinkOutputAccessor> res(new core::LinkOutputMultiplexor(this,makeUniqueProxyName(name)));
        m_multiplex_link_outputs.insert(res);
        for (auto p : proxies) p->setMultiplex(res.get());
        return res.get();
    }

    template<class T>
    inline core::BaseMultiplexorSignalOutputAccessor * create_multiplex_OutputSignal(const char * name, const std::list<SignalOut<T>*> & links) {
        std::vector<core::OutputProxy*> proxies;
        for (const auto& link : links) {
            if (auto p = expose_output(link)) {
                proxies.push_back(p);
            }
        }

        std::shared_ptr<core::BaseMultiplexorSignalOutputAccessor> res(new core::SignalOutputMultiplexor(this,makeUniqueProxyName(name)));
        m_multiplex_signal_outputs.insert(res);
        for (auto p : proxies) p->setMultiplex(res.get());
        return res.get();
    }

private:
    InternalSofaContext m_sofa;
};


}

