#if defined(__clang__)
#pragma clang diagnostic ignored "-Wkeyword-macro"
#endif
#include <assist/sofaplugin/SofaFactory.h>
#include <sofa/core/ObjectFactory.h>
#include <sofa/core/objectmodel/BaseObjectDescription.h>

#include <assist/sofaplugin/SofaRoot.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <sofa/defaulttype/RigidTypes.h>

//////////////////////////////////////////////////////
/////Evil hack to access private members            //
/////Redefine all the private members as public !!! //
//////////////////////////////////////////////////////
#define private public
#define protected public

#include <sofa/component/statecontainer/MechanicalObject.h>

#undef protected
#undef private

namespace assist::sofaplugin {

// SofaRoot releases its wrappers while SOFA objects are still alive. Keep the
// registries available through process teardown, regardless of DSO order.
static auto & s_objects_wrapper = *new std::unordered_map<sofa::core::objectmodel::BaseObject *,std::shared_ptr<AssistSofaObjectWrapper>>;
class SofaDataLifetimeObserver;
struct DataWrapperEntry {
    std::shared_ptr<AssistSofaParamsWrapper> wrapper;
    SofaDataLifetimeObserver * observer;
};
static auto & s_data_wrapper = *new std::unordered_map<sofa::core::objectmodel::BaseData *,DataWrapperEntry>;
static auto & s_nodes_wrapper = *new std::unordered_map<sofa::simulation::Node *,std::shared_ptr<AssistSofaNodeWrapper>>;
static auto & s_promoting_nodes = *new std::unordered_set<sofa::simulation::Node *>;
class SofaNodeLifetimeObserver;
static auto & s_node_observers = *new std::unordered_map<sofa::simulation::Node *,SofaNodeLifetimeObserver *>;

class SofaNodeLifetimeObserver : public sofa::core::objectmodel::DDGNode {
public:
    SofaNodeLifetimeObserver(sofa::simulation::Node * node, sofa::core::objectmodel::BaseData * data)
    : m_node(node), m_data(data), m_detaching(false) { data->addOutput(this); }
    void update() override {}
    void notifyEndEdit() override {}
    void detach() {
        m_detaching = true;
        m_data->delOutput(this);
        m_data = nullptr;
    }
protected:
    void doDelInput(DDGNode * input) override {
        DDGNode::doDelInput(input);
        if (m_detaching) return;
        s_node_observers.erase(m_node);
        s_nodes_wrapper.erase(m_node);
        delete this;
    }
private:
    sofa::simulation::Node * m_node;
    sofa::core::objectmodel::BaseData * m_data;
    bool m_detaching;
};

static void detachNodeObserver(sofa::simulation::Node * node) {
    auto it = s_node_observers.find(node);
    if (it == s_node_observers.end()) return;
    auto * observer = it->second;
    s_node_observers.erase(it);
    observer->detach();
    delete observer;
}

static void attachNodeObserver(sofa::simulation::Node * node) {
    if (s_node_observers.count(node)) return;
    if (auto * data = node->findData("name"))
        s_node_observers[node] = new SofaNodeLifetimeObserver(node, data);
}

bool isPromotingSofaNode(sofa::simulation::Node * node) { return s_promoting_nodes.count(node) != 0; }

sofa::simulation::Node * promoteSofaNode(sofa::simulation::Node * old, AssistSofaNodeWrapper * wrapper) {
    if (!old || dynamic_cast<AssistSofaNode *>(old) || dynamic_cast<SofaRoot *>(old)) return old;
    sofa::simulation::Node::SPtr retained(old);
    auto replacement = sofa::core::objectmodel::New<AssistSofaNode>();
    replacement->setName(old->getName());
    const auto dataFields = old->getDataFields();
    for (auto * data : dataFields) {
        if (auto * matching = replacement->findData(data->getName())) matching->read(data->getValueString());
        else {
            std::vector<std::string> aliases;
            for (const auto & alias : old->getDataAliases()) {
                if (alias.second == data) aliases.push_back(alias.first);
            }
            const std::string name = aliases.empty() ? data->getName() : aliases.front();
            old->removeData(data);
            replacement->addData(data, name);
            for (size_t i = 1; i < aliases.size(); ++i)
                replacement->addAlias(data, aliases[i].c_str());
        }
    }
    static_cast<AssistSofaNode *>(replacement.get())->inheritInitialization(old->isInitialized());

    s_promoting_nodes.insert(old);
    const auto objects = old->object;
    for (const auto & object : objects) {
        old->removeObject(object);
        replacement->addObject(object);
    }
    const auto children = old->child;
    for (const auto & child : children) {
        old->removeChild(child);
        replacement->addChild(child);
    }

    const auto parents = old->getParents();
    for (auto * baseParent : parents) {
        auto * parent = dynamic_cast<sofa::simulation::Node *>(baseParent);
        if (!parent) continue;
        size_t index = 0;
        while (index < parent->child.size() && parent->child[index].get() != old) ++index;
        parent->addChild(replacement);
        if (index < parent->child.size() - 1)
            parent->child.swap(std::next(parent->child.begin(), index), std::prev(parent->child.end()));
        parent->removeChild(old);
    }
    auto it = s_nodes_wrapper.find(old);
    if (it != s_nodes_wrapper.end() && it->second.get() == wrapper) {
        auto owned = std::move(it->second);
        s_nodes_wrapper.erase(it);
        s_nodes_wrapper.emplace(replacement.get(), std::move(owned));
        detachNodeObserver(old);
        attachNodeObserver(replacement.get());
    }
    s_promoting_nodes.erase(old);
    return replacement.get();
}

static void releaseSofaDataWrapper(sofa::core::objectmodel::BaseData * data, bool destroyedBySofa);

class SofaDataLifetimeObserver : public sofa::core::objectmodel::DDGNode {
public:
    explicit SofaDataLifetimeObserver(sofa::core::objectmodel::BaseData * data) : m_data(data), m_detaching(false) { data->addOutput(this); }
    void update() override {}
    void notifyEndEdit() override {}
    void detach() {
        m_detaching = true;
        m_data->delOutput(this);
        m_data = nullptr;
    }
protected:
    void doDelInput(DDGNode * input) override {
        DDGNode::doDelInput(input);
        if (m_detaching) return;
        releaseSofaDataWrapper(m_data, true);
        m_data = nullptr;
        delete this;
    }
private:
    sofa::core::objectmodel::BaseData * m_data;
    bool m_detaching;
};

static void releaseSofaDataWrapper(sofa::core::objectmodel::BaseData * data, bool destroyedBySofa) {
    auto it = s_data_wrapper.find(data);
    if (it == s_data_wrapper.end()) return;
    auto wrapper = std::move(it->second.wrapper);
    auto * observer = it->second.observer;
    s_data_wrapper.erase(it);
    wrapper->invalidateSofaData(destroyedBySofa);
    wrapper.reset();
    if (!destroyedBySofa) {
        observer->detach();
        delete observer;
    }
}

void releaseSofaObjectWrappers(sofa::core::objectmodel::BaseObject * object) {
    if (!object) return;
    for (auto * data : object->getDataFields()) releaseSofaDataWrapper(data, false);
    s_objects_wrapper.erase(object);
}

void releaseSofaWrappers(sofa::simulation::Node * root) {
    if (!root) return;
    for (auto & child : root->child) releaseSofaWrappers(child.get());
    for (auto & object : root->object) releaseSofaObjectWrappers(object.get());
    for (auto * data : root->getDataFields()) releaseSofaDataWrapper(data, false);
    detachNodeObserver(root);
    s_nodes_wrapper.erase(root);
}

AssistSofaNodeWrapper * findAssistNode(sofa::simulation::Node * node) {
    if (auto * root = dynamic_cast<SofaRoot*>(node)) return root;
    auto it = s_nodes_wrapper.find(node);
    if (it != s_nodes_wrapper.end()) return it->second.get();
    return dynamic_cast<AssistSofaNode*>(node);
}

Iterable<SofaEntry > SofaEntry::getSofaEntries() {
    std::vector<sofa::core::ObjectFactory::ClassEntry::SPtr> sofa_raw;
    sofa::core::ObjectFactory::getInstance()->getAllEntries(sofa_raw);

    std::vector<sofaplugin::SofaEntry> sofa_entries;
    for (auto r : sofa_raw) {
        for (auto m : r->creatorMap) {
            sofa_entries.push_back(sofaplugin::SofaEntry(m.second,
                                                         r->className,
                                                         core::helper::NameDecoder::decodeTemplateName(m.second->type())));
        }
    }

    return assist::core::makeContainerIterable<SofaEntry>(std::move(sofa_entries));
}

AssistSofaObjectWrapper * toAssistObject(sofa::core::objectmodel::BaseObject * obj) {
    if (obj == NULL) return NULL;

    auto res = dynamic_cast<AssistSofaObjectWrapper *>(obj);
    if (res) return res;

    auto it = s_objects_wrapper.find(obj);
    if (it != s_objects_wrapper.cend()) return it->second.get();


    auto assist_sofa = SofaWrapperFactory::invoke(obj);
    if (! assist_sofa) return NULL;

    s_objects_wrapper[obj] = std::shared_ptr<AssistSofaObjectWrapper>(assist_sofa);
    return assist_sofa;
}

AssistSofaParamsWrapper * toAssistData(sofa::core::objectmodel::BaseData * data) {
    if (!data) return nullptr;
    auto existing = s_data_wrapper.find(data);
    if (existing != s_data_wrapper.end()) return existing->second.wrapper.get();

    auto owner = data->getOwner();
    if (!owner) {
        std::cerr << "AssistSofaParamsWrapper::owner is null" << std::endl;
        return NULL;
    }

    if (auto base = dynamic_cast<sofa::core::objectmodel::BaseObject*>(owner)) {
        auto assist = toAssistObject(base);
        if (!assist) {
            std::cerr << "toAssistObject base is null" << std::endl;
            return NULL;
        }

        auto wrapper = std::make_shared<AssistSofaParamsWrapper>(assist,data);
        auto * result = wrapper.get();
        s_data_wrapper.emplace(data, DataWrapperEntry{std::move(wrapper),new SofaDataLifetimeObserver(data)});
        return result;
    } else if(auto node = dynamic_cast<sofa::simulation::Node*>(owner)) {
        auto assist = toAssistNode(node);
        if (!assist) {
            std::cerr << "toAssistObject node is null" << std::endl;
            return NULL;
        }

        auto wrapper = std::make_shared<AssistSofaParamsWrapper>(assist,data);
        auto * result = wrapper.get();
        s_data_wrapper.emplace(data, DataWrapperEntry{std::move(wrapper),new SofaDataLifetimeObserver(data)});
        return result;
    }

    std::cerr << "AssistSofaParamsWrapper::base is null : " << core::helper::NameDecoder::decodeFullName(typeid(*owner)) << std::endl;
    return NULL;

}

AssistSofaNodeWrapper * toAssistNode(sofa::simulation::Node * obj) {
    if (obj == NULL) return NULL;
    if (auto * existing = findAssistNode(obj)) return existing;

    auto it = s_nodes_wrapper.find(obj);
    if (it == s_nodes_wrapper.cend()) {
        std::shared_ptr<AssistSofaNodeWrapper> res(new SofaNodeWrapper(obj));
        s_nodes_wrapper[obj] = res;
        attachNodeObserver(obj);
        return res.get();
    }
    return it->second.get();
}


class DefaultSofaObject : public AssistSofaObjectWrapper {
public:

    DefaultSofaObject(sofa::core::objectmodel::BaseObject * obj)
    : AssistSofaObjectWrapper()
    , m_sofa_object(obj) {}

    sofa::core::objectmodel::BaseObject * getSofa() const override { return m_sofa_object; }

    std::string getClassName() const override { return m_sofa_object->getClassName(); }

    Iterable<core::BaseConnectable> getSofaConnectable() const override {
        return core::makeFilterIterable<core::BaseConnectable>(getSofa()->getDataFields(),[](sofa::core::objectmodel::BaseData* data) {
                            return sofaplugin::toAssistData(data);
                        });
    }

    void object_added_in_sofa() override {
        getSofa()->setName(assist::core::RootContext::getRootContext()->makeUniqueName(getClassName()));
    }

private:
    sofa::core::objectmodel::BaseObject * m_sofa_object;//do not increment counter of SPtr in sofa ==> everithing will be delete as soon as the sofa object disapears
};

template<class Real, class T>
class SofaLiveReadVecAccessor final : public core::ReadVecAccessor<Real> {
public:
    using Vec = sofa::type::vector<T>;

    explicit SofaLiveReadVecAccessor(sofa::core::objectmodel::Data<Vec> * data) : m_data(data) {}

    unsigned size() const override { return m_data->getValue().size(); }
    unsigned value_size() const override { return sizeof(T)/sizeof(Real); }
    unsigned raw_size() const override { return m_data->getValue().size()*sizeof(T); }
    const std::type_info * getValTypeInfo() const override { return &typeid(T); }
    const std::type_info * getVecTypeInfo() const override { return &typeid(Vec); }
    const Real * data() const override { return reinterpret_cast<const Real*>(m_data->getValue().data()); }
    const Real * get(unsigned i) const override { return reinterpret_cast<const Real*>(&m_data->getValue()[i]); }
    void update() override {}

private:
    sofa::core::objectmodel::Data<Vec> * m_data;
};

template<class Real, class T>
std::shared_ptr<core::BaseReadVecAccessor> read_cpu_data_vec(sofa::core::objectmodel::Data<sofa::type::vector<T> > * vec) {
    return std::make_shared<SofaLiveReadVecAccessor<Real,T>>(vec);
}

template<class Real, class T>
std::shared_ptr<core::BaseWriteVecAccessor> write_cpu_data_vec(sofa::core::objectmodel::Data<sofa::type::vector<T> > * vec) {
    return {new core::TWriteVecAccessor<Real, sofa::type::vector<T> >(vec->beginEdit()),
        [vec](core::BaseWriteVecAccessor * accessor) {
            delete static_cast<core::TWriteVecAccessor<Real, sofa::type::vector<T>> *>(accessor);
            vec->endEdit();
        }};
}

static void initSofaDefaultWrapper(void) __attribute__((constructor));
static void initSofaDefaultWrapper(void) {
    SofaWrapperFactory::add<sofa::core::objectmodel::BaseComponent>([](sofa::core::objectmodel::BaseComponent * obj) { return new DefaultSofaObject(obj); });

    SofaReadDataVecFactory::add<sofa::core::objectmodel::Data<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Coord> > >(&read_cpu_data_vec<double,sofa::defaulttype::Rigid3dTypes::Coord>);
    SofaReadDataVecFactory::add<sofa::core::objectmodel::Data<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Deriv> > >(&read_cpu_data_vec<double,sofa::defaulttype::Rigid3dTypes::Deriv>);

    SofaWriteDataVecFactory::add<sofa::core::objectmodel::Data<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Coord> > >(&write_cpu_data_vec<double,sofa::defaulttype::Rigid3dTypes::Coord>);
    SofaWriteDataVecFactory::add<sofa::core::objectmodel::Data<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Deriv> > >(&write_cpu_data_vec<double,sofa::defaulttype::Rigid3dTypes::Deriv>);

    SofaReadDataVecFactory::add<sofa::core::objectmodel::Data<sofa::type::vector<sofa::type::Vec3d> > >(&read_cpu_data_vec<double,sofa::type::Vec3d>);
    SofaReadDataVecFactory::add<sofa::core::objectmodel::Data<sofa::type::vector<sofa::type::Vec3f> > >(&read_cpu_data_vec<float,sofa::type::Vec3f>);

    SofaWriteDataVecFactory::add<sofa::core::objectmodel::Data<sofa::type::vector<sofa::type::Vec3d> > >(&write_cpu_data_vec<double,sofa::type::Vec3d>);
    SofaWriteDataVecFactory::add<sofa::core::objectmodel::Data<sofa::type::vector<sofa::type::Vec3f> > >(&write_cpu_data_vec<float,sofa::type::Vec3f>);
}

}
