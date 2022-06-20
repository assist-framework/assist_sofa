#pragma once

#include <ros2/sofaplugin/SofaSimulation.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <ros2/sofaplugin/SofaDataFactory.h>

namespace ros2::sofaplugin {

class FromSofaData : public flow::BaseObject {
public:

    Data<SofaSimulation::DataSofaSimulation> d_simulation;
    Data<std::string> d_dataPath;
    Data<std::string> d_type;
    DataCallback c_callback;

    DataCallback c_callbackType;

    FromSofaData()
    : d_simulation(initData(&d_simulation, "simulation","Simulation data"))
    , d_dataPath(initData(&d_dataPath, "path","Data path in sofa"))
    , d_type(initData(&d_type, "type","Data type from sofa")) {
        d_simulation.setOption(flow::DataOption::IN);

        c_callbackType.addInput(&d_type);
        c_callbackType.addCallback([=]() {
            if (d_type.getValue().empty()) return;

            if (m_data != NULL) {
                if (m_data->getType() == d_type.getValue()) return;
            }

            m_data = SofaDataFactory::createFromSofaData(d_type.getValue(),this);
        });


        c_callback.addInputs({&d_dataPath,&d_simulation});
        c_callback.addCallback([=]() {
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

            sofa::core::objectmodel::BaseData * data = object->findData(path_data);
            if (data == NULL) {
                serr << "Cannot find data with path " << path_data << sendl;
                return;
            }

            d_type.setValue(data->getValueTypeString());
            if (m_data) m_data->setData(data);
        });
    }

protected:
    DataSofa::SPtr m_data;

};

}
