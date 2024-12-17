\defgroup -Group Group
\defgroup -Group-assist assist
\ingroup -Group
\defgroup -Group-assist-sofaplugin sofaplugin
\ingroup -Group-assist
\defgroup -Group-assist-sofaplugin-SofaRoot SofaRoot
\ingroup -Group-assist-sofaplugin
##Description

##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>Name of the component
+ **printLog** (<em>bool</em>): <br>Print the log of the component on terminal
+ **filename** (<em>assist::core::Filename</em>): <br>filename to scn sofa
+ **sofa_path** (<em>std::vector<std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> >, std::allocator<std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> > > ></em>): <br>External path to search for sofa data
+ **dt** (<em>double</em>): <br>Override dt in sofa
+ **root** (<em>assist::sofaplugin::SofaRoot::SofaRootAccessor</em>): <br>Root accessor

\defgroup -Sofa Sofa
\defgroup -Sofa-assist assist
\ingroup -Sofa
\defgroup -Sofa-assist-sofaplugin sofaplugin
\ingroup -Sofa-assist
\defgroup -Sofa-assist-sofaplugin-CopyJacobian CopyJacobian
\ingroup -Sofa-assist-sofaplugin
##Description
Component to copy the constraint jacobian matrix only when desired

\defgroup -Sofa-assist-sofaplugin-CopyJacobian-Vec3d CopyJacobian<Vec3d>
\ingroup -Sofa-assist-sofaplugin-CopyJacobian 
##Description
Component to copy the constraint jacobian matrix only when desired

##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>object name
+ **printLog** (<em>bool</em>): <br>if true, emits extra messages at runtime.
+ **tags** (<em>sofa::core::objectmodel::TagSet</em>): <br>list of the subsets the object belongs to
+ **bbox** (<em>sofa::type::BoundingBox</em>): <br>this object bounding box
+ **componentState** (<em>sofa::core::objectmodel::ComponentState</em>): <br>The state of the component among (Dirty, Valid, Undefined, Loading, Invalid).
+ **listening** (<em>bool</em>): <br>if true, handle the events, otherwise ignore the events
+ **stateIn** (<em>sofa::linearalgebra::CompressedRowSparseMatrixConstraint<sofa::defaulttype::RigidDeriv<3u, double>, sofa::linearalgebra::CRSConstraintPolicy></em>): <br>link to input Mechanical State
+ **stateOut** (<em>sofa::linearalgebra::CompressedRowSparseMatrixConstraint<sofa::defaulttype::RigidDeriv<3u, double>, sofa::linearalgebra::CRSConstraintPolicy></em>): <br>link to output Mechanical State
+ **steps** (<em>int</em>): <br>Number of time steps before new constraint Jacobian copy
##Output Signals: 
+ __connection__ : Signal event called at connection
+ __disconnection__ : Signal event called at connection

\defgroup -Sofa-assist-sofaplugin-CopyJacobian-Vec3d CopyJacobian<Vec3d>
\ingroup -Sofa-assist-sofaplugin-CopyJacobian 
##Description
Component to copy the constraint jacobian matrix only when desired

##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>object name
+ **printLog** (<em>bool</em>): <br>if true, emits extra messages at runtime.
+ **tags** (<em>sofa::core::objectmodel::TagSet</em>): <br>list of the subsets the object belongs to
+ **bbox** (<em>sofa::type::BoundingBox</em>): <br>this object bounding box
+ **componentState** (<em>sofa::core::objectmodel::ComponentState</em>): <br>The state of the component among (Dirty, Valid, Undefined, Loading, Invalid).
+ **listening** (<em>bool</em>): <br>if true, handle the events, otherwise ignore the events
+ **stateIn** (<em>sofa::linearalgebra::CompressedRowSparseMatrixConstraint<sofa::type::Vec<3u, double>, sofa::linearalgebra::CRSConstraintPolicy></em>): <br>link to input Mechanical State
+ **stateOut** (<em>sofa::linearalgebra::CompressedRowSparseMatrixConstraint<sofa::type::Vec<3u, double>, sofa::linearalgebra::CRSConstraintPolicy></em>): <br>link to output Mechanical State
+ **steps** (<em>int</em>): <br>Number of time steps before new constraint Jacobian copy
##Output Signals: 
+ __connection__ : Signal event called at connection
+ __disconnection__ : Signal event called at connection

\defgroup -Sofa-assist-sofaplugin-DebugSofaToAssistVec3d DebugSofaToAssistVec3d
\ingroup -Sofa-assist-sofaplugin
##Description
Debug task for converting and interacting with SOFA Vec3d data within the Assist framework.
##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>Name of the component
+ **printLog** (<em>bool</em>): <br>Print the log of the component on terminal
+ **assist_out** (<em>assist::core::Vec<3, double></em>): <br>Assist Vec3d
##Input Links: 
+ __sofa_in__ : Sofa Vec3d
##Output Signals: 
+ __connection__ : Signal event called at connection
+ __disconnection__ : Signal event called at connection

\defgroup -Sofa-assist-sofaplugin-MouseForceField MouseForceField
\ingroup -Sofa-assist-sofaplugin
##Description
Direct linear solver based on Sparse LDL^T factorization, implemented with the CSPARSE library

##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>object name
+ **printLog** (<em>bool</em>): <br>if true, emits extra messages at runtime.
+ **tags** (<em>sofa::core::objectmodel::TagSet</em>): <br>list of the subsets the object belongs to
+ **bbox** (<em>sofa::type::BoundingBox</em>): <br>this object bounding box
+ **componentState** (<em>sofa::core::objectmodel::ComponentState</em>): <br>The state of the component among (Dirty, Valid, Undefined, Loading, Invalid).
+ **listening** (<em>bool</em>): <br>if true, handle the events, otherwise ignore the events
+ **rayleighStiffness** (<em>double</em>): <br>Rayleigh damping - stiffness matrix coefficient
+ **stiffness** (<em>double</em>): <br>stiffness of the sptring
##Output Signals: 
+ __connection__ : Signal event called at connection
+ __disconnection__ : Signal event called at connection

\defgroup -Sofa-assist-sofaplugin-SofaAnimate SofaAnimate
\ingroup -Sofa-assist-sofaplugin
##Description
Task for animating and updating SOFA scene objects during simulation steps.
##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>Name of the component
+ **printLog** (<em>bool</em>): <br>Print the log of the component on terminal
+ **steps** (<em>unsigned int</em>): <br>Number of performed simulation steps
##Output Links: 
+ __root__ : Simulation data
##Input Signals: 
+ __signal__ : Simulation data
##Output Signals: 
+ __connection__ : Signal event called at connection
+ __disconnection__ : Signal event called at connection

\defgroup -Sofa-sofa sofa
\ingroup -Sofa
\defgroup -Sofa-sofa-defaulttype defaulttype
\ingroup -Sofa-sofa
\defgroup -Sofa-sofa-defaulttype-RigidCoord RigidCoord
\ingroup -Sofa-sofa-defaulttype
##Description
Assist data for a rigid 3D coordinate using SOFA types.
\defgroup -Sofa-sofa-defaulttype-RigidCoord-3u-double RigidCoord<3u, double>
\ingroup -Sofa-sofa-defaulttype-RigidCoord 
##Description
Assist data for a rigid 3D coordinate using SOFA types.
##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>Name of the component

\defgroup -Sofa-sofa-defaulttype-RigidDeriv RigidDeriv
\ingroup -Sofa-sofa-defaulttype
##Description
Assist data for a rigid 3D derivative using SOFA types.
\defgroup -Sofa-sofa-defaulttype-RigidDeriv-3u-double RigidDeriv<3u, double>
\ingroup -Sofa-sofa-defaulttype-RigidDeriv 
##Description
Assist data for a rigid 3D derivative using SOFA types.
##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>Name of the component

\defgroup -Sofa-sofa-type type
\ingroup -Sofa-sofa
\defgroup -Sofa-sofa-type-Quat Quat
\ingroup -Sofa-sofa-type
##Description
Assist data for a quaternion using SOFA types.
\defgroup -Sofa-sofa-type-Quat-double Quat<double>
\ingroup -Sofa-sofa-type-Quat 
##Description
Assist data for a quaternion using SOFA types.
##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>Name of the component

\defgroup -Sofa-sofa-type-Vec Vec
\ingroup -Sofa-sofa-type
##Description
Assist data for a 3D vector using SOFA types.
\defgroup -Sofa-sofa-type-Vec-3u-double Vec<3u, double>
\ingroup -Sofa-sofa-type-Vec 
##Description
Assist data for a 3D vector using SOFA types.
##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>Name of the component

\defgroup -Sofa-sofa-type-vector vector
\ingroup -Sofa-sofa-type
##Description
Assist data for a vector of unsigned integers using SOFA types.
\defgroup -Sofa-sofa-type-vector-unsignedint-sofa-type-CPUMemoryManager-unsignedint- vector<unsigned int, sofa::type::CPUMemoryManager<unsigned int> >
\ingroup -Sofa-sofa-type-vector 
##Description
Assist data for a vector of unsigned integers using SOFA types.
##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>Name of the component

\defgroup -Sofa-sofa-type-vector-unsignedint-sofa-type-CPUMemoryManager-unsignedint- vector<unsigned int, sofa::type::CPUMemoryManager<unsigned int> >
\ingroup -Sofa-sofa-type-vector 
##Description
Assist data for a vector of unsigned integers using SOFA types.
##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>Name of the component

\defgroup -Sofa-sofa-type-vector-unsignedint-sofa-type-CPUMemoryManager-unsignedint- vector<unsigned int, sofa::type::CPUMemoryManager<unsigned int> >
\ingroup -Sofa-sofa-type-vector 
##Description
Assist data for a vector of unsigned integers using SOFA types.
##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>Name of the component

\defgroup -Sofa-sofa-type-vector-unsignedint-sofa-type-CPUMemoryManager-unsignedint- vector<unsigned int, sofa::type::CPUMemoryManager<unsigned int> >
\ingroup -Sofa-sofa-type-vector 
##Description
Assist data for a vector of unsigned integers using SOFA types.
##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>Name of the component

\defgroup -Sofa-sofa-type-vector-unsignedint-sofa-type-CPUMemoryManager-unsignedint- vector<unsigned int, sofa::type::CPUMemoryManager<unsigned int> >
\ingroup -Sofa-sofa-type-vector 
##Description
Assist data for a vector of unsigned integers using SOFA types.
##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>Name of the component

\defgroup -Task Task
\defgroup -Task-assist assist
\ingroup -Task
\defgroup -Task-assist-sofaplugin sofaplugin
\ingroup -Task-assist
\defgroup -Task-assist-sofaplugin-SofaEventVisitor SofaEventVisitor
\ingroup -Task-assist-sofaplugin
##Description

##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>Name of the component
+ **printLog** (<em>bool</em>): <br>Print the log of the component on terminal
##Input Signals: 
+ __root__ : 
##Output Signals: 
+ __connection__ : Signal event called at connection
+ __disconnection__ : Signal event called at connection

\defgroup -Task-assist-sofaplugin-SofaPauseVisitor SofaPauseVisitor
\ingroup -Task-assist-sofaplugin
##Description

##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>Name of the component
+ **printLog** (<em>bool</em>): <br>Print the log of the component on terminal
##Input Signals: 
+ __root__ : 
##Output Signals: 
+ __connection__ : Signal event called at connection
+ __disconnection__ : Signal event called at connection

\defgroup -Task-assist-sofaplugin-SofaSimulationTimer SofaSimulationTimer
\ingroup -Task-assist-sofaplugin
##Description
SofaSimulationTimer
##Parameters: 
+ **name** (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): <br>Name of the component
+ **printLog** (<em>bool</em>): <br>Print the log of the component on terminal
+ **stepRange** (<em>assist::core::Vec<2, unsigned int></em>): <br>Simulation step range data
+ **stepMin** (<em>unsigned int</em>): <br>Min step data
+ **stepMax** (<em>unsigned int</em>): <br>Max step data
##Input Links: 
+ __timeStep__ : Time step of the simulation
##Output Signals: 
+ __connection__ : Signal event called at connection
+ __disconnection__ : Signal event called at connection
+ __extractData__ : Signal to recover data from the simulation
+ __exportData__ : Signal to export data after its recovery

