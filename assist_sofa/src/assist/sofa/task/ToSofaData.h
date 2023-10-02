#pragma once

#include <assist/sofa/data/SofaSimulation.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <assist/sofa/data/SofaDataFactory.h>
#include <assist/core/type/DataListOption.h>


namespace assist::sofaplugin {

class ToSofaData : public core::TaskNode {
public:

    core::DataLinkOut<BaseDataSofaContext> d_simulation;
	core::Params<std::string> d_dataPath;
	core::Params<core::ListOption<sofaFactoryKey>> d_type;

    typedef std::shared_ptr<ToSofaData> SPtr;
    typedef std::weak_ptr<ToSofaData> WPtr;

    ToSofaData()
    : d_simulation(initLink(&d_simulation, "simulation","Simulation data"))
    , d_dataPath(initParams(&d_dataPath, "path","Data path in sofa"))
    , d_type(initParams(&d_type, core::ListOption<sofaFactoryKey>(&SofaDataFactory::getRegisteredKeys()), "type","Data type from sofa"))
    , m_data(NULL)
    , m_sofa_data(NULL)
    , m_isDirty(true) {

		d_type.addCallback([this](){
            m_data = NULL;
            m_data = SofaDataFactory::createToSofaData(d_type.beginEdit().selected(),this);
			changePathIfDirty();
            if (m_data!=NULL && m_sofa_data!=NULL)
                m_data->setData(m_sofa_data);
        });


        installTask("pathChanged", [this](core::TaskEvent *){ pathChanged();})
        .addRequirements(core::TaskRequirement_Connected::create({&d_simulation}))
        .addInputs(core::TaskInput_OnTaskValidation::create())
        ;

        installTask("changePathIfDirty",[this](core::TaskEvent *){ changePathIfDirty();})
        .addInputs(core::TaskInput_OnModification::create({&d_simulation}))
        .addRequirements(core::TaskRequirement_Connected::create({&d_simulation}))
        ;

        installTask("Disconnection", [this](core::TaskEvent *){ m_data->setData(NULL); m_sofa_data = NULL; m_isDirty=true; })
        .addInputs(core::TaskInput_OnDisconnection::create({&d_simulation}))
        ;



		d_dataPath.addCallback([this]{pathChanged();});


    }

	virtual void init() override
	{
		pathChanged();
	}

	void changePathIfDirty()
	{
		if(m_isDirty)
			pathChanged();
	}

	void pathChanged()
	{
		m_isDirty = true;
        if (!d_simulation.isConnected()) return;
        if (d_simulation.getValue().getRoot() == NULL) return;




        auto root = d_simulation.getValue().getRoot();

		char delimiter = '.';
		std::string path = d_dataPath.getValue();
		size_t npos = path.find_last_of(delimiter);
		if (npos==std::string::npos) {
			serr << "Error you need to provide a path /path/to/object.DataPath but " << path << " is provided" << sendl;
			return;
		}

		std::string path_object = path.substr(0,npos);
		std::string path_data = path.substr(npos+1,path.length());

		sofa::core::objectmodel::BaseObject * object = root->get<sofa::core::objectmodel::BaseObject>(path_object);
		if (object == NULL) {
			serr << "Cannot find object with path " << path_object << sendl;
			return;
		}

		m_sofa_data = object->findData(path_data);
		if (m_sofa_data == NULL) {
			serr << "Cannot find data with path " << path_data << sendl;
			return;
		}

		if (m_data != NULL) {
			if (m_data->getTypes() != d_type.getValue().selected()) return;
		}

		if (m_data!=NULL && m_sofa_data!=NULL)
		{
			m_data->setData(m_sofa_data);
			m_isDirty = false;
            m_data -> update();


        }
	}

protected:
    DataSofa::SPtr m_data;
    sofa::core::objectmodel::BaseData * m_sofa_data;
	bool m_isDirty;
};

}
