#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>

#include <assist/sofa/data/SofaSimulation.h>
#include <assist/sofa/SofaDataWrapper.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/Context.h>

namespace assist::sofaplugin {

class SofaObject : public core::TaskNode {
public:
    typedef std::shared_ptr<SofaObject> SPtr;

    //This class  stores the data you want to see as either Params/DataOut/DataLinkIN
    class SofaParamExporter {
    public:

        SofaParamExporter(SofaObject * o)
        : m_object(o) {}

        inline friend std::istream& operator >> ( std::istream& in, SofaParamExporter& ) { return in; }

        inline friend std::ostream& operator << ( std::ostream& out, const SofaParamExporter& ) { return out; }

        SofaObject * getSofaObject() const { return m_object; }

    private:
        SofaObject * m_object;
    };

    Params<SofaParamExporter> d_params_exporter;
    DataLinkIn<BaseDataSofaContext> d_root;

    SofaObject(sofa::core::objectmodel::BaseObject::SPtr obj)
    : d_params_exporter(initParams(&d_params_exporter,SofaParamExporter(this), "ParamExporter","List of exported sofa params"))
    , d_root(initLink(&d_root,"Context","root of sofa"))
    , m_object(obj)
    {
        installTask("Connection",[this](core::TaskEvent*){
             d_root.getValue().getRoot()->addObject(m_object);

             for (auto it=m_object->getLinks().begin();it!=m_object->getLinks().end();it++) {
                sofa::core::objectmodel::BaseLink * link = (*it);
                link->updateLinks();
//std::cout << "link = " << link->getName() << " = " << link->getPath() << std::endl;
             }

             m_object->init();
        })
        .addRequirements(core::TaskRequirement_Connected::create({&d_root}))
        .addInputs(core::TaskInput_OnTaskValidation::create())
//        .addInputs(core::TaskInput_OnConnection::create({&d_root}))
        ;

        installTask("Disconnection",[this](core::TaskEvent*){
            d_root.getValue().getRoot()->removeObject(m_object);
        })
        .addInputs(core::TaskInput_OnDisconnection::create({&d_root}))
        ;


//        core::TaskInput_OnModification::SPtr input = core::TaskInput_OnModification::create({});
//        installTask("PARAMCALLBACK",[this](core::TaskEvent*){
//            std::cout << "PARAMCALLBACK" << std::endl;
//        })
//        .addInputs(input)
//        ;

        d_name.addCallback([=]() {
            m_object->setName(d_name.getValue());
        });

//        for (auto it=m_object->getDataFields().cbegin();it!=m_object->getDataFields().cend();it++) {
//            sofa::core::objectmodel::BaseData * data = (*it);

//            core::BaseParameter::BaseInitParams initParam(data->getName(), data->getHelp(), this);
//            SofaParam::SPtr param(new SofaParam(initParam,data));
//            m_sofa_params.insert(param);

//            core::BaseDataLinkContainer::InitLink initLink(data->getName(), data->getHelp(), this);
//            SofaDataOut::SPtr dataout(new SofaDataOut(initLink,data));
//            m_assist_dataout.insert(dataout);

//            SofaDataLinkIn::SPtr datain(new SofaDataLinkIn(initLink,data));
//            m_assist_linkin.insert(datain);

//        }

//        d_params_exporter.addCallback(std::bind(&SofaObject::updateParams,this));
    }

    virtual ~SofaObject() {
        m_sofa_params.clear();
        m_assist_dataout.clear();
        m_assist_linkin.clear();
        m_object = NULL;
    }

    sofa::core::objectmodel::BaseObject::SPtr getSofaObject() {
        return m_object;
    }

//    void updateParams() {
//        std::set<SofaParam::SPtr> to_delete_sofa_params;
//        std::set<SofaDataOut::SPtr> to_delete_sofa_dataout;
//        std::set<SofaDataLinkIn::SPtr> to_delete_sofa_linkin;

//        for (auto it=m_sofa_params.cbegin();it!=m_sofa_params.cend();it++) {
//            if (! containsParams((*it)->getName())) to_delete_sofa_params.insert(*it);
//        }

//        for (auto it=m_assist_dataout.cbegin();it!=m_assist_dataout.cend();it++) {
//            if (! containsDataout((*it)->getName())) to_delete_sofa_dataout.insert(*it);
//        }

//        for (auto it=m_assist_linkin.cbegin();it!=m_assist_linkin.cend();it++) {
//            if (! containsLinkin((*it)->getName())) to_delete_sofa_linkin.insert(*it);
//        }

//        for (auto it=to_delete_sofa_params.cbegin();it!=to_delete_sofa_params.cend();it++) m_sofa_params.erase(*it);
//        for (auto it=to_delete_sofa_dataout.cbegin();it!=to_delete_sofa_dataout.cend();it++) m_assist_dataout.erase(*it);
//        for (auto it=to_delete_sofa_linkin.cbegin();it!=to_delete_sofa_linkin.cend();it++) m_assist_linkin.erase(*it);

//        for (auto it=getParams().cbegin();it!=exporter.getParams().cend();it++) createParams(*it);
//        for (auto it=getDataout().cbegin();it!=exporter.getDataout().cend();it++) createDataout(*it);
//        for (auto it=getLinkin().cbegin();it!=exporter.getLinkin().cend();it++) createLinkin(*it);
//    }

    SofaParam::SPtr addParams(const std::string & name) {
        for (auto it=m_sofa_params.cbegin();it!=m_sofa_params.cend();it++) {
            if ((*it)->getName()==name) return *it;
        }

        sofa::core::objectmodel::BaseData * data = getSofaData(name);
        if (data == NULL) {
            serr << "Cannot create data with name " << name << sendl;
            return NULL;
        }
        core::BaseParameter::BaseInitParams initParam(data->getName(), data->getHelp(), this);
        SofaParam::SPtr param(new SofaParam(initParam,data));
        m_sofa_params.insert(param);
        return param;
    }

    SofaLink::SPtr addLink(const std::string & name) {
        for (auto it=m_sofa_link.cbegin();it!=m_sofa_link.cend();it++) {
            if ((*it)->getName()==name) return *it;
        }

        sofa::core::objectmodel::BaseLink * link = getSofaLink(name);
        if (link == NULL) {
            serr << "Cannot create link with name " << name << sendl;
            return NULL;
        }
        core::BaseParameter::BaseInitParams initParam(link->getName(), link->getHelp(), this);
        SofaLink::SPtr param(new SofaLink(initParam,link));
        m_sofa_link.insert(param);

        return param;
    }

    SofaDataOut::SPtr addDataout(const std::string & name) {
        for (auto it=m_assist_dataout.cbegin();it!=m_assist_dataout.cend();it++) {
            if ((*it)->getName()==name) return *it;
        }
        sofa::core::objectmodel::BaseData * data = getSofaData(name);
        if (data == NULL) {
            serr << "Cannot create data with name " << name << sendl;
            return NULL;
        }
        core::BaseDataLinkContainer::InitLink initLink(data->getName(), data->getHelp(), this);
        SofaDataOut::SPtr dataout(new SofaDataOut(initLink,data));
        m_assist_dataout.insert(dataout);
        return dataout;
    }

    SofaDataLinkIn::SPtr addLinkin(const std::string & name) {
        for (auto it=m_assist_linkin.cbegin();it!=m_assist_linkin.cend();it++) {
            if ((*it)->getName()==name) return *it;
        }
        sofa::core::objectmodel::BaseData * data = getSofaData(name);
        if (data == NULL) {
            serr << "Cannot create data with name " << name << sendl;
            return NULL;
        }
        core::BaseDataLinkContainer::InitLink initLink(data->getName(), data->getHelp(), this);
        SofaDataLinkIn::SPtr datain(new SofaDataLinkIn(initLink,data));
        m_assist_linkin.insert(datain);
        return datain;
    }

    sofa::core::objectmodel::BaseData * getSofaData(const std::string & name) {
        for (auto it=m_object->getDataFields().cbegin();it!=m_object->getDataFields().cend();it++) {
            sofa::core::objectmodel::BaseData * data = (*it);

            if (data->getName() == name) return data;
        }
        return NULL;
    }

    sofa::core::objectmodel::BaseLink * getSofaLink(const std::string & name) {
        for (auto it=m_object->getLinks().cbegin();it!=m_object->getLinks().cend();it++) {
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
        if (setSofaLink(name,value)) return;

        serr << "Error data = " << name << " does not exist nor in sofa nor in assist" << sendl;
    }

    bool setSofaParam(const std::string & name, const std::string & value) {
        //If it's not a known parameter seach in sofa
        auto * data = getSofaData(name);
        if (data == NULL) return false;

        SofaParam::SPtr param = addParams(name);
        if (param) {
            param->setValueString(value.c_str());
//            data->read(value);
            return true;
        }
        return false;
    }

    bool setSofaLink(const std::string & name, const std::string & value) {
        //If it's not a known parameter seach in sofa
        auto * data = getSofaData(name);
        if (data == NULL) return false;

        SofaLink::SPtr link = addLink(name);
        if (link) {
            link->setValueString(value.c_str());
            return true;
        }
        return false;
    }

    bool containsParams(const std::string & str) const {
        for (auto it=m_sofa_params.cbegin();it!=m_sofa_params.cend();it++) {
            if ((*it)->getName() == str) return true;
        }
        return false;
    }

    bool containsLink(const std::string & str) const {
        for (auto it=m_sofa_link.cbegin();it!=m_sofa_link.cend();it++) {
            if ((*it)->getName() == str) return true;
        }
        return false;
    }

    bool containsDataout(const std::string & str) const {
        for (auto it=m_assist_dataout.cbegin();it!=m_assist_dataout.cend();it++) {
            if ((*it)->getName() == str) return true;
        }
        return false;
    }

    bool containsLinkin(const std::string & str) const {
        for (auto it=m_assist_linkin.cbegin();it!=m_assist_linkin.cend();it++) {
            if ((*it)->getName() == str) return true;
        }
        return false;
    }

    void delParams(const std::string & name) {
        for (auto it=m_sofa_params.cbegin();it!=m_sofa_params.cend();it++) {
            if ((*it)->getName() == name) {
                m_sofa_params.erase(it);
                return;
            }
        }
    }

    void delLink(const std::string & name) {
        for (auto it=m_sofa_link.cbegin();it!=m_sofa_link.cend();it++) {
            if ((*it)->getName() == name) {
                m_sofa_link.erase(it);
                return;
            }
        }
    }

    void delDataout(const std::string & name) {
        for (auto it=m_assist_dataout.cbegin();it!=m_assist_dataout.cend();it++) {
            if ((*it)->getName() == name) {
                m_assist_dataout.erase(it);
                return;
            }
        }
    }


    void delLinkin(const std::string & name) {
        for (auto it=m_assist_linkin.cbegin();it!=m_assist_linkin.cend();it++) {
            if ((*it)->getName() == name){
                m_assist_linkin.erase(it);
                return;
            }
        }
    }

    void init() {
//        m_object->init() ;
    }

    core::BaseDataLinkIn::WPtr getInputLink(const std::string & name) override {
        auto link = TaskNode::getObjectFromName(name,m_links_input);
        if (link.lock()) return link;

        auto new_link = addLinkin(name);
        return new_link;
    }

    core::BaseDataLinkContainer::WPtr getOutputData(const std::string & name) override {
        auto dataout = TaskNode::getObjectFromName(name,m_data_output);
        if (dataout.lock()) return dataout;

        auto new_dataout = addDataout(name);
        return new_dataout;
    }


//    inline void load_object(core::helper::TreeElement::SPtr e) override {
//        core::TaskNode::load_object(e);
//    }

    inline void save_object(core::helper::TreeElement::SPtr component) override {
        if (d_root.isConnected()) return;
        core::TaskNode::save_object(component);
    }

    inline void save_connection(core::helper::TreeElement::SPtr component) override {
        if (d_root.isConnected()) return;
        core::TaskNode::save_connection(component);
    }

    void save_object_as_sofa(core::helper::TreeElement::SPtr node) {
        core::TaskNode::save_object(node);
    }


    static SofaObject::SPtr createSofaObject(core::helper::TreeElement::SPtr node);

private:
    sofa::core::objectmodel::BaseObject::SPtr m_object;
    std::set<SofaParam::SPtr> m_sofa_params;
    std::set<SofaLink::SPtr> m_sofa_link;

    std::set<SofaDataOut::SPtr> m_assist_dataout;
    std::set<SofaDataLinkIn::SPtr> m_assist_linkin;
};

}
