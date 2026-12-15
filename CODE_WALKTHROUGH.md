# Code walkthrough

## CPU execution

1. cpp/main.cpp reads the scene path, output path, dimensions and optional camera, checker coordinate and checker lighting modes. It validates the arguments and catches exceptions. A nonzero exit indicates failure.
2. cpp/scene.cpp readScene reads lines, removes comments and parses a record type, three values and a fourth parameter. It collects objects, colors and lights in order. The parser normalizes plane equations and light directions, checks counts and constructs a Scene. Fixed camera mode needs an eye and ambient record. Free camera mode also needs up and forward.
3. cpp/renderer.cpp render allocates a packed RGB buffer. It constructs the camera basis once. Each pixel uses its center, with the top row corresponding to positive screen up. A unit ray starts at the eye and points through the screen sample.
4. trace calls closestHit in cpp/geometry.cpp. intersect computes sphere roots or solves the plane equation. closestHit tightens the upper bound as it finds nearer surfaces. A miss returns black.
5. An opaque hit uses ambient, diffuse and specular terms. lightSample determines whether a light reaches the point and supplies a direction. A shadow query checks the segment to a spotlight or the unbounded ray to a directional light. Plane checker parity controls diffuse color. The reference option also scales ambient and uses the PDF sample's negative-coordinate boundary convention.
6. A mirror redirects the ray. A glass sphere uses transmitted to refract through the sphere, including rays beginning inside and bounded internal reflections. trace follows the new ray up to five optical transitions. Unresolved paths return black.
7. render clamps each channel to [0,1] and rounds to an 8-bit value. cpp/png.cpp writePng validates the buffer and calls stb to write the PNG. A write failure propagates to main.

For example, a pixel hitting a red sphere first gets its surface normal. If a light is visible, the red diffuse contribution and white specular contribution are added to ambient. The result is converted to RGB bytes. A mirror pixel instead follows its reflected ray until an opaque hit, a miss or the limit.

## WebGL execution

1. Serve webgl over HTTP. webgl/index.html loads the scripts and canvas. webgl/main.js creates the WebGL2 context, loads shader text, checks compilation and linking, and creates a fullscreen quad.
2. The scene is defined in sphere.js, plane.js and light.js. camera.js stores position and a quaternion orientation. It derives normalized forward, right and up vectors. Keyboard events update movement and toggle animation with P. A canvas click requests pointer lock, and mouse movement rotates the camera while locked.
3. Each animation frame updates the camera and scene, uploads uniforms and draws the quad. The vertex shader interpolates screen coordinates. The fragment shader scales coordinates for the canvas aspect ratio and constructs a ray.
4. raytracer.frag intersectScene checks spheres and the plane. shade evaluates lighting and shadow rays. calcColor iterates over optical hits, calling throughGlass for a full sphere traversal. The shader shades an opaque hit or returns black on a miss or exhausted budget.
5. FragColor is clamped and written to the framebuffer. Shader tests use controlled scenes and readPixels to check actual rendered values. The displayed FPS counts animation callbacks and does not measure GPU completion.

## Manual pointer-lock and mouse-look check

From the repository root run the following and leave the terminal open.

    cd webgl
    python -m http.server 8080

1. In a desktop browser open http://127.0.0.1:8080/?debug=1. Allow the page to finish loading.
2. Click inside the rendered canvas. Confirm the debug overlay reports pointer lock and the cursor disappears. If the browser shows a permission prompt, decide whether to allow it.
3. Move the physical mouse right and left, then up and down. Confirm the scene rotates and the Forward values change in both axes.
4. Press Escape. Confirm the cursor returns and pointer lock becomes false. Repeat the click and movement once.
5. Record the browser version and outcome. If lock is denied, record the console message. Keyboard movement and automated quaternion tests alone do not verify physical mouse input.

## Useful entry points

- tests/core_tests.cpp and tests/analytical_tests.cpp exercise geometry, lighting, parsing and optical paths.
- tests/run_scenes.py renders the nine fixtures. tests/audit_compare.py computes image metrics and writes comparison panels.
- cpp/fft_bonus.cpp traces a checker-only plane, executes FFTW, selects a practical sampling rate, reconstructs the image and saves spectra and metrics.
