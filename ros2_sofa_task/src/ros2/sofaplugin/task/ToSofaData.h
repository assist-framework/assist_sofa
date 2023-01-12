//#pragma once
//
//#include <ros2/sofaplugin/SofaSimulation.h>
//#include <sofa/core/objectmodel/DataCallback.h>
//#include <ros2/sofaplugin/SofaDataFactory.h>
//#include <ros2/flow/data/DataListOption.h>
//
//namespace ros2::sofaplugin {
//
//class ToSofaData : public flow::BaseObject {
//public:
//
//    Data<SofaSimulation::DataSofaSimulation> d_simulation;
//    Data<std::string> d_dataPath;
//    Data<flow::ListOption<std::string> > d_type;
//    DataCallback c_callback;
//    DataCallback c_callbackType;
//
//    ToSofaData()
//    : d_simulation(initData(&d_simulation, "simulation","Simulation data"))
//    , d_dataPath(initData(&d_dataPath, "path","Data path in sofa"))
//    , d_type(initData(&d_type, flow::ListOption<std::string>(&SofaDataFactory::getRegisteredKeys()), "type","Data type from sofa"))
//    , m_data(NULL)
//    , m_sofa_data(NULL) {
//        d_simulation.setOption(flow::DataOption::IN);
//
//        c_callbackType.addInput(&d_type);
//        c_callbackType.addCallback([=](){
//            m_data = NULL;
//            m_data = SofaDataFactory::createToSofaData(d_type.getValueString(),this);
//            if (m_data!=NULL && m_sofa_data!=NULL)
//                m_data->setData(m_sofa_data);
//        });
//
//        c_callback.addInputs({&d_dataPath,&d_simulation});
//        c_callback.addCallback([=]() {
//            if (d_simulation.getValue().getRoot() == NULL) return;
//
//            auto root = d_simulation.getValue().getRoot();
//
//            char delimiter = '.';
//            std::string path = d_dataPath.getValue();
//            size_t npos = path.find_last_of(delimiter);
//            if (npos==std::string::npos) {
//                serr << "Error you need to provide a path /path/to/object.DataPath but " << path << " is provided" << sendl;
//                return;
//            }
//
//            std::string path_object = path.substr(0,npos);
//            std::string path_data = path.substr(npos+1,path.length());
//
//            sofa::core::objectmodel::BaseObject * object = root->get<sofa::core::objectmodel::BaseObject>(path_object);
//            if (object == NULL) {
//                serr << "Cannot find object with path " << path_object << sendl;
//                return;
//            }
//
//            m_sofa_data = object->findData(path_data);
//            if (m_sofa_data == NULL) {
//                serr << "Cannot find data with path " << path_data << sendl;
//                return;
//            }
//
//            if (m_data != NULL) {
//                if (m_data->getType() == d_type.getValue().selected()) return;
//            }
//
//            if (m_data!=NULL && m_sofa_data!=NULL)
//                m_data->setData(m_sofa_data);
//        });
//    }
//
//protected:
//    DataSofa::SPtr m_data;
//    sofa::core::objectmodel::BaseData * m_sofa_data;
//};
//
//}
