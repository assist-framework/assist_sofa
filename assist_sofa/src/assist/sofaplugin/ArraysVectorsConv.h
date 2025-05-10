#pragma once
#include <assist/core/model/Base.h>
#include <assist/core/helper/Scheduler.h>
#include <chrono>

#include <assist/core/components/RTScheduler.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>

#include <assist/core/components/RTScheduler.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/vector.h>
#include <assist/core/type/fixed_array.h>
#include <sofa/type/fixed_array.h>
#include <sofa/defaulttype/VecTypes.h>
#include <sofa/type/Vec.h>


#include <iostream>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <cstring>
#include <vector>
#include <string>
#include <assist/core/helper/Scheduler.h>



namespace assist::sofaplugin {

class ArraysVectorsConv : public core::TaskNode {
public:


    using visual_index_type = unsigned int;
    typedef sofa::type::fixed_array<visual_index_type, 3> VisualTriangle;
    typedef sofa::type::vector<VisualTriangle> VisualTriangles;

    typedef fixed_array<visual_index_type, 3> assistVisualTriangle;
    typedef std::vector<assistVisualTriangle> assistVisualTriangles;



    DataLinkIn<VisualTriangles> sofa_triangles;
    DataOut<assistVisualTriangles> assist_triangles;


    Params<bool> d_trigger;

/*!
* \fn OpenCVScheduler()
* \brief Scheduler constructor
*/
    ArraysVectorsConv()
    : sofa_triangles(initLink(&sofa_triangles, "sofa_triangles", "link vector of the sofa triangles"))
    , assist_triangles(initDataOut(&assist_triangles, "assist_triangles ", "send the converted vector triangles"))
    , d_trigger(initParams(&d_trigger, "trigger", "Number of ms ellapsed between updates"))
    {

         d_trigger.addCallback([this](){execute(NULL);});
        installTask("Arrays Vectors Conv", std::bind(&ArraysVectorsConv::execute,this,std::placeholders::_1))
        .addRequirements(core::TaskRequirement_Connected::create({&sofa_triangles}))
        .addRequirements(core::TaskRequirement_Connected::create({&sofa_triangles}))
//        .addRequirements(core::TaskRequirement_DataValid::create({&d_input}))
        .addInputs(core::TaskInput_OnTaskValidation::create())
//        .addInputs(core::TaskInput_OnDataValidation::create({&d_input}))
        .addInputs(core::TaskInput_OnModification::create({&sofa_triangles}))
        ;

    }

    virtual ~ArraysVectorsConv() {}

    void execute(core::TaskEvent * ev) {
        // std::cout << "TASK FOR ASSIST SHARED OBJECT EXECUTED in:" << core::helper::NameDecoder::decodeClassName(*ev->getTypeInfo()) << " : " << d_input.getValue() << std::endl;
        std::cout << "TASK FOR ArraysVectors Convertion EXECUTED" << std::endl;
    

        // Convert it to std::vector with assist::core::fixed_array
        auto stdVectorWithAssist = convertToStdVectorWithAssist(sofa_triangles.getValue());

        assist_triangles.setValue(stdVectorWithAssist);

        std::cout << "count: " << assist_triangles.getValue().size() << std::endl;
    }

    assist::core::fixed_array<visual_index_type, 3> convertVisualTriangleToAssistFixedArray(const sofa::type::fixed_array<visual_index_type, 3>& sofaTriangle) {
        assist::core::fixed_array<visual_index_type, 3> assistTriangle;
        std::copy(sofaTriangle.begin(), sofaTriangle.end(), assistTriangle.begin());
        return assistTriangle;
    }

    std::vector<assist::core::fixed_array<visual_index_type, 3>> convertToStdVectorWithAssist(
        const sofa::type::vector<sofa::type::fixed_array<visual_index_type, 3>>& sofaVector) {

        std::vector<assist::core::fixed_array<visual_index_type, 3>> stdVector;

        for (const auto& sofaTriangle : sofaVector) {
            stdVector.push_back(convertVisualTriangleToAssistFixedArray(sofaTriangle));
        }

        return stdVector;
    }


    
    private:

        
};

class SofaAssistVecConv : public core::TaskNode {
    public:
        using SofaVec3d = sofa::type::Vec<3, double>;
        using AssistVec3d = assist::core::Vec<3, double>;
    
        using SofaVector = sofa::type::vector<SofaVec3d>;
        using AssistVector = std::vector<AssistVec3d>;
    
        DataLinkIn<SofaVector> sofa_vectors;
        DataOut<AssistVector> assist_vectors;
    
        Params<bool> d_trigger;
    
        /*!
         * \fn SofaAssistVecConv()
         * \brief Scheduler constructor
         */
        SofaAssistVecConv()
            : sofa_vectors(initLink(&sofa_vectors, "sofa_vectors", "link vector of the sofa Vec3d")),
              assist_vectors(initDataOut(&assist_vectors, "assist_vectors", "send the converted vector of Assist Vec3d")),
              d_trigger(initParams(&d_trigger, "trigger", "Number of ms elapsed between updates")) {
    
            d_trigger.addCallback([this]() { execute(NULL); });
    
            installTask("Sofa to Assist Vec Conversion", std::bind(&SofaAssistVecConv::execute, this, std::placeholders::_1))
                .addRequirements(core::TaskRequirement_Connected::create({&sofa_vectors}))
                .addInputs(core::TaskInput_OnTaskValidation::create())
                .addInputs(core::TaskInput_OnModification::create({&sofa_vectors}));
        }
    
        virtual ~SofaAssistVecConv() {}
    
        void execute(core::TaskEvent* ev) {
            std::cout << "TASK FOR SofaAssistVecConv EXECUTED" << std::endl;
    
            // Convert SofaVector to AssistVector
            auto convertedVector = convertToAssistVector(sofa_vectors.getValue());
    
            assist_vectors.setValue(convertedVector);
    
            std::cout << "Converted vector size: " << assist_vectors.getValue().size() << std::endl;
        }
    
    private:
        AssistVec3d convertSofaVecToAssistVec(const SofaVec3d& sofaVec) {
            AssistVec3d assistVec;
            std::copy(sofaVec.begin(), sofaVec.end(), assistVec.begin());
            return assistVec;
        }
    
        AssistVector convertToAssistVector(const SofaVector& sofaVector) {
            AssistVector assistVector;
            assistVector.reserve(sofaVector.size());
    
            for (const auto& sofaVec : sofaVector) {
                assistVector.push_back(convertSofaVecToAssistVec(sofaVec));
            }
    
            return assistVector;
        }
    };
    

}
