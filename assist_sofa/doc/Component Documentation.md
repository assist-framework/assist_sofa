<p>This page is generated automatically.</p><p>Here you can find all the components listed in the factory for the plugin <strong>assist_sofa</strong>.</p>

 + \ref ComponentassistsofapluginSofaAnimate

 + \ref ComponentassistsofapluginSofaStep

 + \ref ComponentassistsofapluginSofaRoot

 + \ref ComponentassistcoreVecReaderassistcoreVec3doublestdvector

 + \ref ComponentassistcoreVecWritersofatypeVec3udoublesofatypevector


\defgroup Component Component


\defgroup Componentassist assist
\ingroup Component


\defgroup Componentassistcore assist::core
\ingroup Componentassist


\defgroup ComponentassistcoreVecReader VecReader
\ingroup Componentassistcore


\defgroup ComponentassistcoreVecReaderassistcoreVec3doublestdvector VecReader<assist::core::Vec<3, double>, std::vector>
\ingroup ComponentassistcoreVecReader
<h2>Description:</h2>
<p>
Reads frames of vector data from a file and outputs them sequentially.

**Inputs**
- `filePath`: Path to the input file.
- `tick`: Signal to read the next frame.
- `loop`: Whether to loop back at the end.
- `startLine`, `endLine`: Playback range.

**Outputs**
- `positions`: Vector of positions for the current frame.
</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li><li><strong>filePath</strong> (<em>assist::core::Filename</em>): Input file path</li><li><strong>loop</strong> (<em>bool</em>): Loop back to start when EOF</li><li><strong>startLine</strong> (<em>int</em>): First line (1-based) in playback window</li><li><strong>endLine</strong> (<em>int</em>): Last line (1-based, -1 = auto last)</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Tasks</strong></summary>
<div style='margin-left: 1em'>
<ul><li> <strong></strong>: 
Reads frames of vector data from a file and outputs them sequentially.

**Inputs**
- `filePath`: Path to the input file.
- `tick`: Signal to read the next frame.
- `loop`: Whether to loop back at the end.
- `startLine`, `endLine`: Playback range.

**Outputs**
- `positions`: Vector of positions for the current frame.
<ul><li><strong>Input:</strong><ul><li><em>TaskInput_OnModification</em>: {<strong>[]</strong>}</li><li><em>TaskInput_OnAnySignal</em>: {<strong>Input signal executing on OnAnySignal</strong>}</li><li><em>TaskInput_OnTaskValidation</em>: {<strong>TaskInput_OnTaskValidation</strong>}</li></ul></li></ul></li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>positions</b> : Output positions read from file</li>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
<li><b>filePath</b> : Input file path</li>
<li><b>loop</b> : Loop back to start when EOF</li>
<li><b>startLine</b> : First line (1-based) in playback window</li>
<li><b>endLine</b> : Last line (1-based, -1 = auto last)</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_inoutput(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an inoutput link</li>
<li><b>get_input(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an input link</li>
<li><b>get_output(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an output link</li>
<li><b>get_param(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get  a pointer to a parameter of the task</li>
<li><b>print_tasks(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an output link</li>
</ul>
</details>


\defgroup ComponentassistcoreVecWriter VecWriter
\ingroup Componentassistcore


\defgroup ComponentassistcoreVecWritersofatypeVec3udoublesofatypevector VecWriter<sofa::type::Vec<3u, double>, sofa::type::vector>
\ingroup ComponentassistcoreVecWriter
<h2>Description:</h2>
<p>
Writes vector positions to a file, either on modification or on external trigger.

**Inputs**
- `positions`: Vector of positions to write.
- `filePath`: Output file path.
- `flush`: Whether to flush after each write.
- `signalOnly`: If true, writes only when externally triggered.

**Outputs**
- (None)
</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li><li><strong>filePath</strong> (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): Output file path</li><li><strong>flush</strong> (<em>bool</em>): Flush after each write</li><li><strong>signalOnly</strong> (<em>bool</em>): Write only when triggered by signal</li></ul><h3>Input Links:</h3><ul><li><strong>positions</strong>: Link to positions (vector<T>)</li></ul><h3>Output Links:</h3><ul></ul><h3>InOutput Links:</h3><ul></ul><h2>Data List Input:</h2><ul></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Tasks</strong></summary>
<div style='margin-left: 1em'>
<ul><li> <strong></strong>: 
Writes vector positions to a file, either on modification or on external trigger.

**Inputs**
- `positions`: Vector of positions to write.
- `filePath`: Output file path.
- `flush`: Whether to flush after each write.
- `signalOnly`: If true, writes only when externally triggered.

**Outputs**
- (None)
<ul><li><strong>Requirements:</strong><ul><li><em>TaskRequirement_Connected</em>: {<strong>[positions ]</strong>}</li></ul></li></ul><ul><li><strong>Input:</strong><ul><li><em>TaskInput_OnModification</em>: {<strong>[]</strong>}</li><li><em>TaskInput_OnAnySignal</em>: {<strong>Input signal executing on OnAnySignal</strong>}</li></ul></li></ul></li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>positions</b> : Link to positions (vector<T>)</li>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
<li><b>filePath</b> : Output file path</li>
<li><b>flush</b> : Flush after each write</li>
<li><b>signalOnly</b> : Write only when triggered by signal</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_inoutput(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an inoutput link</li>
<li><b>get_input(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an input link</li>
<li><b>get_output(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an output link</li>
<li><b>get_param(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get  a pointer to a parameter of the task</li>
<li><b>print_tasks(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an output link</li>
</ul>
</details>


\defgroup Componentassistsofaplugin assist::sofaplugin
\ingroup Componentassist


\defgroup ComponentassistsofapluginSofaAnimate SofaAnimate
\ingroup Componentassistsofaplugin
<h2>Description:</h2>
<p>
Animates the Sofa simulation using the current frequency parameter.

**Inputs**
- `freq`: Time step for simulation update.

**Outputs**
- `root`: The Sofa simulation accessor.
</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li><li><strong>freq</strong> (<em>double</em>): Elapsed time between Sofa updates</li></ul><h3>Input Links:</h3><ul></ul><h3>Output Links:</h3><ul><li><strong>root</strong>: Simulation data</li></ul><h3>InOutput Links:</h3><ul></ul><h2>Data List Input:</h2><ul></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Tasks</strong></summary>
<div style='margin-left: 1em'>
<ul><li> <strong></strong>: 
Animates the Sofa simulation using the current frequency parameter.

**Inputs**
- `freq`: Time step for simulation update.

**Outputs**
- `root`: The Sofa simulation accessor.
<ul><li><strong>Requirements:</strong><ul><li><em>TaskRequirement_Connected</em>: {<strong>[root ]</strong>}</li></ul></li></ul><ul><li><strong>Input:</strong><ul><li><em>TaskInput_OnTaskValidation</em>: {<strong>TaskInput_OnTaskValidation</strong>}</li></ul></li></ul></li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>root</b> : Simulation data</li>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
<li><b>freq</b> : Elapsed time between Sofa updates</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_inoutput(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an inoutput link</li>
<li><b>get_input(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an input link</li>
<li><b>get_output(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an output link</li>
<li><b>get_param(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get  a pointer to a parameter of the task</li>
<li><b>print_tasks(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an output link</li>
</ul>
</details>


\defgroup ComponentassistsofapluginSofaRoot SofaRoot
\ingroup Componentassistsofaplugin
<h2>Description:</h2>
<p>* The `SofaRoot` component provides a bridge between the Assist framework
                 * and a SOFA simulation root node. It exposes access to the underlying
                 * SOFA scene, synchronizes names and state, and offers control utilities
                 * such as animation, stepping, and visitor execution. This component
                 * serves as the main entry point for integrating and managing SOFA
                 * simulations within an Assist graph.</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li><li><strong>sofa_path</strong> (<em>std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> ></em>): External path to search for sofa data</li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
<li><b>sofa_path</b> : External path to search for sofa data</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>activate(ARGS...) </b> : from <i>assist_pylib_sofa</i><br>
 Get the gravity of the node</li>
<li><b>createObject(ARGS...) </b> : from <i>assist_pylib_sofa</i><br>
 Create an object</li>
<li><b>getAnimateStatus(ARGS...) </b> : from <i>assist_pylib_sofa</i><br>
 Get the animate status of the scene</li>
<li><b>getContext(ARGS...) </b> : from <i>assist_pylib_sofa</i><br>
 Get a node from the graph</li>
<li><b>getDt(ARGS...) </b> : from <i>assist_pylib_sofa</i><br>
 Get the dt parameter of the node</li>
<li><b>getGravity(ARGS...) </b> : from <i>assist_pylib_sofa</i><br>
 Get the gravity of the node</li>
<li><b>getObject(ARGS...) </b> : from <i>assist_pylib_sofa</i><br>
 Get an object from the graph</li>
<li><b>getSofa(ARGS...) </b> : from <i>assist_pylib_sofa</i><br>
 Get Sofa pyhton object</li>
<li><b>getState(ARGS...) </b> : from <i>assist_pylib_sofa</i><br>
 Get a node from the graph</li>
<li><b>getTime(ARGS...) </b> : from <i>assist_pylib_sofa</i><br>
 Get the time of the simulation</li>
<li><b>listObjects(ARGS...) </b> : from <i>assist_pylib_sofa</i><br>
 Set the dt parameter of the node</li>
<li><b>propagateTopologicalChanges(ARGS...) </b> : from <i>assist_pylib_sofa</i><br>
 Send topological change visitor</li>
<li><b>setDt(ARGS...) </b> : from <i>assist_pylib_sofa</i><br>
 Set the dt parameter of the node</li>
<li><b>setGravity(ARGS...) </b> : from <i>assist_pylib_sofa</i><br>
 Get the gravity of the node</li>
</ul>
</details>


\defgroup ComponentassistsofapluginSofaStep SofaStep
\ingroup Componentassistsofaplugin
<h2>Description:</h2>
<p>
Performs one or more steps of the Sofa simulation in response to a signal.

**Inputs**
- `steps`: Number of simulation steps to perform.

**Outputs**
- `root`: The Sofa simulation accessor.
</p>
<hr/>
<details open>
<summary><strong><h3>Parameters & Links</h3></strong></summary>
<div style='margin-left: 1em'>
<h3>Parameters:</h3><ul><li><strong>name</strong> (<em>assist::core::BaseNode::NodeNameParam</em>): Name of the component</li><li><strong>printLog</strong> (<em>bool</em>): Print the log of the component on terminal</li><li><strong>steps</strong> (<em>unsigned int</em>): Number of performed simulation steps</li></ul><h3>Input Links:</h3><ul></ul><h3>Output Links:</h3><ul><li><strong>root</strong>: Simulation data</li></ul><h3>InOutput Links:</h3><ul></ul><h2>Data List Input:</h2><ul></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Tasks</strong></summary>
<div style='margin-left: 1em'>
<ul><li> <strong></strong>: 
Performs one or more steps of the Sofa simulation in response to a signal.

**Inputs**
- `steps`: Number of simulation steps to perform.

**Outputs**
- `root`: The Sofa simulation accessor.
<ul><li><strong>Requirements:</strong><ul><li><em>TaskRequirement_Connected</em>: {<strong>[root ]</strong>}</li></ul></li></ul><ul><li><strong>Input:</strong><ul><li><em>TaskInput_OnAnySignal</em>: {<strong>Input signal executing on OnAnySignal</strong>}</li></ul></li></ul></li></ul></div>
</details>
<hr/>
<details open>
<summary><strong>Python Binding</strong></summary>
<p><strong>Attributes</strong></p>
<ul>
<li><b>root</b> : Simulation data</li>
<li><b>name</b> : Name of the component</li>
<li><b>printLog</b> : Print the log of the component on terminal</li>
<li><b>steps</b> : Number of performed simulation steps</li>
</ul>
<p><strong>Methods</strong></p>
<ul>
<li><b>get_inoutput(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an inoutput link</li>
<li><b>get_input(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an input link</li>
<li><b>get_output(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an output link</li>
<li><b>get_param(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get  a pointer to a parameter of the task</li>
<li><b>print_tasks(ARGS...) </b> : from <i>assist_pylib_core</i><br>
 Get a pointer to an output link</li>
</ul>
</details>


