# Assist OpenGL

Assist OpenGL defines reusable rendering resources and components for scientific visualisation. It provides the common layer through which domain plugins contribute geometry or images to an ASSIST graphical application.

The package separates core OpenGL support from AST and ImGui adapters. This keeps rendering data reusable across applications while allowing scene persistence and interactive inspection to be enabled independently.

Use this module for rendering integration; keep scientific computation in its domain plugin and exchange results through typed ASSIST data.

## License

This public ASSIST module is distributed under the MIT License.
