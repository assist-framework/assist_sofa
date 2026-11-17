# Assist SOFA

Assist SOFA connects the SOFA simulation framework to the ASSIST middleware. It lets a workflow load and control SOFA scenes while exchanging simulation data and events with components from imaging, robotics, rendering or acquisition plugins.

## Integration model

SOFA remains responsible for physical simulation and its scene graph. ASSIST provides the surrounding typed component graph and coordination layer. Adapter modules expose selected SOFA data, lifecycle events and visual resources without copying the complete SOFA API into ASSIST.

The package contains focused submodules for AST loading, rendering, ImGui tools, node-editor integration, Python and shared-memory workflows. Only the modules required by a project need to be enabled.

Use Assist Manager to select a release compatible with the installed SOFA version and the desired graphical or Python integrations.

## License

This public ASSIST module is distributed under the MIT License. SOFA and optional third-party dependencies retain their own licences.
