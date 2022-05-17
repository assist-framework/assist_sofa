#pragma once

#include <ros2/sofaplugin/SofaSimulation.h>
#include <sofa/core/objectmodel/DataCallback.h>

namespace ros2::sofaplugin {

template<class FLOW_T,class SOFA_T>
class TDataSofa : public Data<FLOW_T> {
public:

    TDataSofa(flow::BaseObject * own,sofa::core::objectmodel::Data<SOFA_T> * dataSofa)
    : m_dataSofa(dataSofa){
        this->m_name = dataSofa->getName();
        this->m_help = dataSofa->getHelp();
        this->setOption(flow::DataOption::OUT);
        this->setOwner(own);

        c_callback.addInput(m_dataSofa);
        c_callback.addCallback(std::bind(&TDataSofa::updateFromSofa,this));
    }

    const FLOW_T & getValue() const override {
        return *((FLOW_T*) &m_dataSofa->getValue());
    }

    std::string getValueString() const override {
        return m_dataSofa->getValueString();
    }

    void updateFromSofa() {
        this->notifyEndEdit();
    }

private:
    sofa::core::objectmodel::Data<SOFA_T> * m_dataSofa;
    sofa::core::objectmodel::DataCallback c_callback;
};

class FromSofaData : public flow::BaseObject {
public:

    class DataSofa {
    public:

        friend std::istream& operator >> ( std::istream& in, DataSofa & ) { return in; }

        /// Write to an output stream
        friend std::ostream& operator << ( std::ostream& out, const DataSofa & ) { return out; }

        sofa::core::objectmodel::BaseData * getData() const { return m_data; }

        void setData(sofa::core::objectmodel::BaseData * d) { m_data = d; }

    private:
       sofa::core::objectmodel::BaseData * m_data;
    };

    Data<SofaSimulation::DataSofaSimulation> d_simulation;
    Data<std::string> d_dataPath;
//    Data<DataSofa> d_dataSofa;
    DataCallback c_callback;

    FromSofaData()
    : d_simulation(initData(&d_simulation, "simulation","Simulation data"))
    , d_dataPath(initData(&d_dataPath, "path","Data path in sofa"))
//    , d_dataSofa(initData(&d_dataSofa, "sofa","Data in sofa"))
    {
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

//            d_dataSofa.beginEdit()->setData(data);
//            d_dataSofa.endEdit();

            if (addData<int,int>(data)) ;
            else if (addData<unsigned,unsigned>(data)) ;
            else if (addData<double,double>(data)) ;
            else if (addData<std::string,std::string>(data));
            else if (addData<std::vector<Vec3d>,sofa::type::vector<sofa::type::Vector3> >(data));

//            sofa::core::objectmodel::BaseData * data =
        });
    }

    template<class FLOW_T,class SOFA_T>
    bool addData(sofa::core::objectmodel::BaseData * data) {
        if (sofa::core::objectmodel::Data<SOFA_T> * d_sofa_u = dynamic_cast<sofa::core::objectmodel::Data<SOFA_T> *>(data)) {
            registerData(new TDataSofa<FLOW_T,SOFA_T>(this,d_sofa_u));
            return true;
        }
        return false;
    }

protected:


};

}
