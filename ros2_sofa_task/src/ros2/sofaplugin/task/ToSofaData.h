#pragma once

#include <ros2/sofaplugin/data/SofaSimulation.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <ros2/sofaplugin/data/SofaDataFactory.h>
#include <ros2/flow/type/DataListOption.h>


namespace ros2::sofaplugin {

class ToSofaData : public flow::TaskNode {
public:

	flow::DataLinkOut<DataSofaSimulation> d_simulation;
	flow::Params<std::string> d_dataPath;
	flow::Params<flow::ListOption<std::string>> d_type;

    ToSofaData()
    : d_simulation(initLink(&d_simulation, "simulation","Simulation data"))
    , d_dataPath(initParams(&d_dataPath, "path","Data path in sofa"))
    , d_type(initParams(&d_type, flow::ListOption<std::string>(&SofaDataFactory::getRegisteredKeys()), "type","Data type from sofa"))
	, m_isDirty(true)
    , m_data(NULL)
    , m_sofa_data(NULL) {
		d_simulation.setOption(flow::LinkOption::REQUIRED);

		d_type.addCallback([=](){
            m_data = NULL;
            m_data = SofaDataFactory::createToSofaData(d_type.getValueString(),this);
            if (m_data!=NULL && m_sofa_data!=NULL)
                m_data->setData(m_sofa_data);
        });

		d_dataPath.addCallback([=]{m_isDirty = true;});

    }

	virtual void execute() override
	{
		if(m_isDirty)
			pathChanged();
	}

	void pathChanged()
	{
		if (!d_simulation.isSatisfied()) return;
		if (d_simulation->getValue().getRoot() == NULL) return;




		auto root = d_simulation->getValue().getRoot();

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
			if (m_data->getType() == d_type.getValue().selected()) return;
		}

		if (m_data!=NULL && m_sofa_data!=NULL)
		{
			m_data->setData(m_sofa_data);
			m_isDirty = false;

		}

	}

protected:
    DataSofa::SPtr m_data;
    sofa::core::objectmodel::BaseData * m_sofa_data;
	bool m_isDirty;
};

}
