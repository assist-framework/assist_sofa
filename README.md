# Assist SOFA

Assist SOFA connects SOFA physical simulations to the surrounding ASSIST workflow. SOFA remains responsible for mechanics and its scene graph; the modules below expose selected lifecycle, data and visual interfaces.

## Modules

- **`assist_sofa`** provides the core simulation bridge and scene lifecycle.
- **AST modules** load, persist and visualise SOFA-related graph structures.
- **OpenGL, ImGui and node-editor modules** integrate simulation views and controls into graphical applications.
- **Python modules** expose the bridge to scripts, with an optional CUDA adapter.
- **`assist_sofa_sm`** publishes selected simulation data through shared memory.
- **`assist_sofa_utils`** contains reusable SOFA-specific helpers.

Projects enable only the adapters needed by their application rather than importing the complete SOFA API into ASSIST.
