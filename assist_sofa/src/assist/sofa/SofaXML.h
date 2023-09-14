#pragma once

#include <sofa/core/ObjectFactory.h>
#include <assist/sofa/SofaFactory.h>
#include <sofa/core/objectmodel/BaseObjectDescription.h>
#include <assist/sofa/SofaRoot.h>

namespace assist::sofaplugin {

class SofaXML : public core::TaskNode {
public:

    typedef std::shared_ptr<SofaXML> SPtr;
    typedef std::weak_ptr<SofaXML> WPtr;

    core::DataLinkOut<SofaRoot> d_simulation;

    SofaXML()
    : d_simulation(initLink(&d_simulation,"root","Link to root"))
    , m_loaded_xml(NULL) {
        installTask("load",std::bind(&SofaXML::load,this,std::placeholders::_1))
        .addRequirements(core::TaskRequirement_Connected::create({&d_simulation}))
        .addCondition(core::TaskCondition_Lambda::create([this](){ return m_loaded_xml != NULL; }))
        .addInputs(core::TaskInput_OnTaskValidation::create())
        ;
    }


    void load(core::TaskEvent*) {
        core::helper::TreeElement::SPtr e = m_loaded_xml;

        for (auto it=e->attributes().cbegin();it!=e->attributes().cend();it++) {
            if (it->first == "classname") continue;
            else if (it->first == "template") continue;
            else if (it->first == "value") continue;
            else if (it->first == "id") {
                size_t id;
                std::stringstream ss(it->second);
                ss>>id;
                setId(id);
            } else setAttribute(it->first,it->second);
        }

        for (unsigned i=0;i<e->childs().size();i++) {
            core::helper::TreeElement::SPtr child = e->childs()[i];
            load_sofa_root(child,d_simulation.getValue().getRoot().get());
        }

        sofa::simulation::getSimulation()->init(d_simulation.getValue().getRoot().get());
    }

    inline void load_object(core::helper::TreeElement::SPtr e) {
        m_loaded_xml = e;
        core::TaskNode::load_object(e);
    }


    inline void save_object(core::helper::TreeElement::SPtr node) {

        core::helper::TreeElement::SPtr component = core::helper::TreeElement::create(getClassName());
        component->setAttribute("name", getName());
        component->setAttribute("id",getId());

        if (d_simulation.isConnected())
            save_sofa_root(component,d_simulation.getValue().getRoot());

        node->insertEndChild(component);
    }


private:

    inline void load_sofa_root(core::helper::TreeElement::SPtr c,sofa::simulation::Node * ctx) {

        sofa::core::objectmodel::BaseObjectDescription arg;
        arg.setAttribute("type",c->Value());
        for (auto it=c->attributes().cbegin();it!=c->attributes().cend();it++) {
            arg.setAttribute(it->first,it->second);
        }

        if (! c->Attribute("name")) {
            arg.setAttribute("name",core::ClassEntry::getDefaultName(c->Value()));
        }

        if (c->Value() == "Node") {
            auto child_ctx = sofa::simulation::graph::DAGNode::create(NULL,&arg);
            if (! child_ctx) return;

            ctx->addChild(child_ctx);
            for (unsigned i=0;i<c->childs().size();i++)
                load_sofa_root(c->childs()[i],child_ctx.get());
        } else {
            sofa::core::ObjectFactory::getInstance()->createObject(ctx,&arg);
        }
    }


    inline void save_sofa_root(core::helper::TreeElement::SPtr xml, sofa::simulation::Node::SPtr node) {
        for (unsigned i= 0;i<node->object.size(); i++) {
            sofa::core::objectmodel::BaseObject::SPtr sofa_object = node->object[i];
            core::helper::TreeElement::SPtr save_child = core::helper::TreeElement::create(sofa_object->getClassName());

            if (!sofa_object->getTemplateName().empty())
                save_child->setAttribute("template",sofa_object->getTemplateName());

            for (auto it=sofa_object->getDataFields().cbegin();it!=sofa_object->getDataFields().cend();it++) {
                sofa::core::objectmodel::BaseData* data = *it;

                if (! data->isSet()) continue;

                save_child->setAttribute(data->getName(),data->getValueString());
            }

    //        std::cout << "OBJ = " << getValue().getRoot()->object[i]->getName() << std::endl;

            xml->insertEndChild(save_child);
        }


        for (unsigned i= 0;i<node->child.size(); i++) {
            sofa::simulation::Node::SPtr sofa_object = node->child[i];
            core::helper::TreeElement::SPtr save_child = core::helper::TreeElement::create("Node");

            for (auto it=sofa_object->getDataFields().cbegin();it!=sofa_object->getDataFields().cend();it++) {
                sofa::core::objectmodel::BaseData* data = *it;

                if (! data->isSet()) continue;

                save_child->setAttribute(data->getName(),data->getValueString());
            }

            save_sofa_root(save_child,sofa_object);

            xml->insertEndChild(save_child);
        }
    }

private:
    core::helper::TreeElement::SPtr m_loaded_xml;
};

}
