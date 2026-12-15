# Computer Graphics Assignment 2

The project contains a C++17 ray tracer, a WebGL2 fragment shader ray tracer and an optional FFTW sampling experiment. The independent audit and measured limitations are in REQUIREMENTS_AUDIT.md and FINAL_VALIDATION_REPORT.md.

## Build and test

Install CMake 3.20 or newer and a C++17 compiler. From the project root run

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure
    node tests/camera_tests.cjs

For a single-configuration build, render a scene with

    ./build/raytrace tests/fixtures/scene4.txt scene4.png 1000 1000 free

On Windows use raytrace.exe. Multi-configuration generators may place it in build/Release. The optional final argument selects world or planar checker coordinates.

    ./build/raytrace tests/fixtures/scene4.txt scene4.png 1000 1000 fixed world

The default is free camera, world checker coordinates and diffuse-only checker lighting. Fixed mode uses the XY screen at z=0 and accepts scenes without up and forward records. Planar mode constructs orthonormal coordinates on each plane and preserves square dimensions on tilted planes. World mode follows the assignment's x/y checker example.

The optional final argument selects diffuse or reference checker lighting. Reference mode also scales ambient and uses the example's negative-coordinate boundary convention. Use it to reproduce the supplied reference comparisons.

    ./build/raytrace tests/fixtures/scene41.txt scene41.png 1000 1000 free world reference

## WebGL

From webgl run

    python -m http.server 8080

Open http://127.0.0.1:8080/ in a WebGL2 desktop browser. Click the canvas for pointer lock, use WASD to move, Space and Shift to rise and descend, and move the mouse to look. Press P to toggle animation and Escape to release pointer lock.

Open http://127.0.0.1:8080/?test=1 for actual framebuffer checks. The debug overlay is available at ?debug=1. A scale between 0.2 and 1 can be selected with ?scale=0.5. Add &adaptive=1 to opt into automatic resolution adjustment. The displayed FPS counts animation callbacks and does not measure GPU completion.

## FFTW

Install the double-precision FFTW3 development library and configure

    cmake -S . -B build-fft -DBUILD_FFT_BONUS=ON
    cmake --build build-fft --config Release
    ./build-fft/fft_bonus fft-results 1024 0.5 0.05

If needed, pass FFTW_INCLUDE_DIR and FFTW_LIBRARY to CMake. The official Windows package at https://www.fftw.org/install/windows.html provides a DLL and definition file. MinGW can create an import library with dlltool. Place the matching DLL beside the executable or on PATH. FFTW is separately licensed under the GNU GPL. See FFT_NOTES.md.

## Reference validation

Install Python packages Pillow, NumPy and SciPy. Run the following with the executable path appropriate to the generator

    python tests/run_scenes.py build/raytrace renders --checker-lighting reference
    python tests/audit_compare.py renders comparisons
    python -m unittest discover -s tests -p test_metrics.py

The comparison writes reference and render images, a three-panel comparison, absolute and amplified differences, and CSV metrics for each scene. SSIM uses a Gaussian 11-pixel window and averages the RGB channel scores.

To reproduce the separate registration diagnostic, build the registration_probe target, then run

    ./build/registration_probe tests/fixtures/scene41.txt probe41.png 0 2
    python tests/registration_analysis.py tests/fixtures/scene41.txt tests/fixtures/scene41.png renders/scene41.png probe41.png registration41

The probe intentionally varies sample positions for analysis. Production rendering uses pixel centers. The reference sampling convention is inferred from the comparisons.

To compare a local checkout of the official starter, run

    python tests/compare_starter.py path/to/starter starter-comparison

## Conventions

Light directions describe travel from the light. Plane normal and offset are normalized together. The default checker halves diffuse color only. Reference mode also halves ambient, following the sample color function. Specular color stays constant. Reflection and glass each consume one of five secondary steps. A glass traversal includes entry and exit. All objects occlude shadow rays, and the glass model assumes no other objects inside a glass sphere.

Read STUDY_GUIDE.md and CODE_WALKTHROUGH.md for the equations, worked examples and execution flow. The walkthrough includes a manual pointer-lock and mouse-look checklist.

The WebGL starter comes from https://github.com/yachilT/WebGL-Raytracer at commit c3767767be7d11bc27d3951b8eacc9f0549af291. The upstream checkout contained no license file. The bundled gl-matrix license and the stb license in its header are retained.
