# WebGL changes

The official starter was compared at commit c3767767be7d11bc27d3951b8eacc9f0549af291.

- shaders/raytracer.frag implements intersections, Phong shading, bounded shadows, iterative reflection and glass traversal, and aspect-correct rays. The hit record stores a sphere index and material shininess.
- main.js passes material shininess, checks shader errors, handles input and offers optional debug and resolution controls.
- plane.js and sphere.js supply material shininess.
- index.html loads the local gl-matrix dependency and shader-tests.js.
- shader-tests.js exercises the linked shader through framebuffer readback.

The complete comparison is reproducible with tests/compare_starter.py.
