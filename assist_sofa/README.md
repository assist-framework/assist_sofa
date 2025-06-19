📦 assist_sofa Plugin Documentation
Overview

The assist_sofa plugin extends the ASSIST framework by providing seamless integration with the SOFA framework. It enables users to create, configure, and manipulate SOFA components directly within the ASSIST graphical environment.

This plugin acts as a bridge between ASSIST and SOFA, making it easier to build simulation pipelines and interact with SOFA scene data from within the ASSIST node-based editor.
✨ Features

    Create SOFA Components in ASSIST using intuitive node interfaces.

    Connect and edit data fields of SOFA objects through ASSIST’s graphical UI.

    Real-time interaction with the SOFA simulation graph.

    Data binding between ASSIST and SOFA fields (e.g., Vec3, Data<float>, etc.).

    Support for custom components and extension via additional SOFA plugins.

🧩 Use Cases

    Quickly prototype SOFA scenes in ASSIST.

    Visually explore and debug SOFA data without writing XML or Python scripts.

    Build hybrid computational graphs combining SOFA simulations and ASSIST-native tools.

🔧 Requirements

    SOFA (version compatible with your ASSIST installation)

    assist_core and assist_node-editor_boost must be available

    Properly linked SOFA plugins if using external components
    
🧠 Internals

The plugin uses ASSIST’s introspection and data interface mechanisms to wrap SOFA’s component graph. SOFA BaseObjects and DataFields are dynamically exposed as ASSIST nodes and pins, allowing live inspection and interaction.