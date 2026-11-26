# Assist OpenGL

Assist OpenGL defines the rendering resources through which scientific plugins contribute geometry to an ASSIST application without owning the renderer.

## Modules

- **`assist_gl`** provides the shared OpenGL data and rendering contracts.
- **`assist_ast_gl`** persists OpenGL-related graph structures.
- **`assist_imgui_gl`** displays OpenGL resources inside ImGui applications.
- **`assist_ast_imgui_gl`** combines persistence with the ImGui/OpenGL integration.

Scientific computation remains in domain plugins; this package handles its visual representation.
