# Requirements audit

Scope is Assignment2.pdf, pages 1–11. PASS means the stated behavior has direct evidence below. PARTIAL identifies a limitation or interpretation. UNVERIFIED means evidence is missing. No grade is inferred from these statuses.

## Evidence key

- C — Stage 3 Release CTest 2/2 and undefined-behavior trap CTest 2/2. Core tests cover intersections, lighting, shadow bounds, parser and camera. Analytical tests cover closed-form Phong, Snell, oblique transmission, depth limits, tilted checks, fixed-only input and quantization.
- R — Nine 1000 × 1000 renders, reference comparisons, SSIM and differences in the evidence archive under scenes. All nine final PNG hashes matched the comparison run and the UBSan run.
- G — Actual WebGL2 framebuffer test page passed eleven checks, with GL error 0. See the browser results in the final report.
- B — Browser UI movement and P toggle observations in the final report. Pointer lock remained false.
- F — Executed FFTW experiment at scale 0.5 and 0.25. Reports and images are in the evidence archive.
- U — Comparison against official starter commit c3767767be7d11bc27d3951b8eacc9f0549af291, with file list and unified diff in starter-comparison.

## Part 1 and common requirements

| Page | Requirement | Implementation | Verification and actual evidence | Status |
|---|---|---|---|---|
| 1–2 | Trace eye rays, find nearest surface and shade | cpp/renderer.cpp render, trace; cpp/geometry.cpp closestHit | C closest-hit and camera tests; R all scenes | PASS |
| 2–3 | Spheres, including positive and inside roots | cpp/geometry.cpp intersect | C near, tangent, miss, inside, nonunit and distant tests | PASS |
| 2–3 | Infinite planes, normalize input equation | cpp/scene.cpp readScene; geometry.cpp intersect | C scaled normal and offset, parallel ray | PASS |
| 3 | Checker squares on planes | cpp/renderer.cpp checkerFactor, planarCheckerFactor | C negative and tilted tests. Default follows the PDF world x/y example. Optional planar mode gives squares on arbitrary planes. | PARTIAL |
| 3 | Dark squares use 0.5 diffuse coefficient | cpp/renderer.cpp trace | C asserts diffuse-only ambient preservation and reference-mode ambient scaling. R compares both modes. Specular stays unchanged. | PASS |
| 2–3 | Black background | cpp/renderer.cpp trace | C miss and R black regions | PASS |
| 2–3, 6 | Global ambient | cpp/renderer.cpp trace | C closed-form RGB Phong result | PASS |
| 2–3, 5 | Directional light | cpp/scene.cpp readScene; renderer.cpp lightSample | C directional shading and closed-form test | PASS |
| 2–4, 5 | Spotlight position, direction and cutoff cosine | cpp/scene.cpp readScene; renderer.cpp lightSample | C cone center and outside tests, R scenes | PASS |
| 2, 4, 6 | Ambient, diffuse, specular and material shininess | cpp/renderer.cpp trace | C analytical RGB and clamp test; R scene highlights | PASS |
| 4 | Hard shadows, finite spotlight segment | cpp/renderer.cpp trace | C blocked light and blocker behind spotlight tests | PASS |
| 4 | Mirror reflection, up to five secondary steps | cpp/renderer.cpp trace; cpp/raytracer.hpp reflect | C five mirrors reach target, sixth returns black | PASS |
| 4 | Sphere transparency, index 1.5, entry and exit | cpp/renderer.cpp transmitted; geometry.cpp refract | C normal and oblique entry and inside exit, 30-degree Snell and trapped TIR tests; G oblique and bounded TIR | PASS |
| 4, 8 | Ignore material color for mirror and glass; count after exit | cpp/renderer.cpp trace, transmitted | C target color through glass and mirror, bounded paths | PASS |
| 8 | Select the farther valid interior sphere intersection | cpp/geometry.cpp intersect; renderer.cpp transmitted | C inside and off-axis glass tests | PASS |
| 2, 5 | Fixed camera, XY screen at z=0 from (-1,-1) to (1,1) | cpp/geometry.cpp Camera::ray; renderer.cpp render | C fixed camera analytical and fixed-only input test | PASS |
| 2, 5 | Free camera from eye, forward, up, distance, width, height | cpp/geometry.cpp Camera::ray; renderer.cpp render | C tilted up and center tests; R nine scenes | PASS |
| 7 | Pixel-center rays and image orientation | cpp/renderer.cpp render | C camera and quantization tests; R registration comparison | PASS |
| 2 | Write PNG with stb | cpp/png.cpp writePng | R nine decoded PNGs; buffer checks | PASS |
| 5 | Parse scene records, material and light ordering | cpp/scene.cpp readScene | C all nine fixtures and invalid count rejection; byte-identical original text copies | PASS |
| 5 | Validate invalid geometry and parameters | cpp/scene.cpp readScene; cpp/main.cpp main | C invalid counts and scaled normals; CLI rejects malformed dimensions | PASS |
| 7 | Design structures and reader before full rendering | cpp/raytracer.hpp; PLAN.md, PROGRESS.md | Source structure and parser inspected; historical development records excluded from the package | PASS |
| 7 | Start with a simple sphere and replace with scene input | tests/core_tests.cpp; tests/fixed_scene.txt | C sphere hit, miss, tangent and fixed scene; R fixtures | PASS |
| 7 | Add Phong, free camera, shadows and optical materials | tests/analytical_tests.cpp; tests/core_tests.cpp | C analytical tests and R outputs | PASS |
| 8 | Clamp each output channel | cpp/renderer.cpp render | C expected bytes 59,148,255 from unclamped RGB 0.23,0.58,1.05 | PASS |
| 8 | Avoid spurious self intersections | cpp/renderer.cpp offset, trace, transmitted | C repeated mirror and glass paths, R shadows | PASS |
| 8 | Validate against all supplied images | tests/run_scenes.py, audit_compare.py | R nine reference/render/difference panels and metrics, including RGB SSIM in both lighting modes | PASS |

## Part 2 and bonuses

| Page | Requirement | Implementation | Verification and actual evidence | Status |
|---|---|---|---|---|
| 9 | Complete official starter fragment shader | webgl/shaders/raytracer.frag | U stub-to-complete diff; G linked shader | PASS |
| 9 | Spheres and plane, closest hit, black background | shader intersectScene, sphereIntersection | G black and opaque pixels, browser scene | PASS |
| 9 | Ambient, directional and spot lights | shader shade | G directional and spotlight pixels; B rendered scene | PASS |
| 9 | Ambient, diffuse, specular materials | shader shade; webgl/sphere.js, plane.js | G opaque lighting and browser highlights; U uniform changes | PASS |
| 9–10 | Camera rays and aspect ratio | shader scaleUV, main; webgl/camera.js | Node camera tests passed; B viewport scene | PASS |
| 10 | Iterative tracing for optical paths | shader calcColor, throughGlass | G five and six glass steps, oblique entry/exit and inside exit | PASS |
| 10 | WASD movement | webgl/main.js updateCam; camera.js move | B position changed for W, A, S and D | PASS |
| 10 | Space and Shift vertical movement | webgl/main.js updateCam | B position changed for Space and Shift | PASS |
| 10 | Click pointer lock and mouse-look | webgl/main.js pointerlockchange and mousemove; camera.js rotate | B click left pointer lock false in the in-app browser. Node camera rotation tests passed. Physical input remains unverified. Physical mouse-look remains unverified. | UNVERIFIED |
| 10 | P scene animation | webgl/main.js keydown and render | B animation changed true to false and false to true | PASS |
| 9, 11 | Bonus shader hard shadows | shader shade | G lit 62 vs shadow 15; finite spotlight distance in source | PASS |
| 9, 11 | Bonus shader reflection | shader calcColor | G mirror target green [0,25,0] | PASS |
| 9, 11 | Bonus shader refraction up to five steps | shader throughGlass, calcColor | G five steps green [0,25,0], six black | PASS |
| 8 | Bonus checker-only scene, adjustable size | cpp/fft_bonus.cpp sample | F plane-only 0.5 and 0.25 runs | PASS |
| 8 | Ray trace baseline | cpp/fft_bonus.cpp sample | F 1024² baseline.png | PASS |
| 8 | 2D FFTW real-to-complex DFT and execute | cpp/fft_bonus.cpp Spectrum | F linked FFTW3, baseline-spectrum.png | PASS |
| 8 | Estimate Nyquist rate from meaningful frequency | cpp/fft_bonus.cpp main | F threshold 0.05 gives bins 38,38 and bound 76; finite threshold is an estimate | PASS |
| 8 | Ray trace at selected sampling rate | cpp/fft_bonus.cpp sample | F 128² samples, 16384 rays | PASS |
| 8 | FFT sampled image and compare | cpp/fft_bonus.cpp Spectrum, main | F sample-spectrum.png, shared-bin error 0.0105747 | PASS |
| 8 | Reconstruction and aliasing analysis | cpp/fft_bonus.cpp reconstruct; FFT_NOTES.md | F reconstruction MAE 0.00775146, RMSE 0.0357599 | PASS |
| 11 | Repository contains both parts | CMakeLists.txt, cpp/, webgl/ | Local Git tree contains both parts | PASS |
| 11 | Submission ZIP with repository URL and ID filename | README.md, local Git tree | URL and IDs unavailable. Publishing and submission were explicitly excluded. | UNVERIFIED |
| 11 | Optional change explanation | CHANGES.md, starter-comparison | U file comparison and change summary | PASS |
| 11 | Demonstrated understanding | STUDY_GUIDE.md | Guide prepared; oral assessment remains with students | UNVERIFIED |

## Stage 3 interpretation and limitations

The default diffuse mode follows the explicit diffuse-only instruction on page 3. The reference mode reproduces the sample color function, which also scales ambient. It is provided for reference comparisons. Both modes were rendered for all nine scenes. World x/y projection follows the sample and can stretch or collapse on tilted planes. The optional planar mode uses orthonormal tangent coordinates, tested on a tilted plane. The square-on-any-plane requirement is therefore PARTIAL in the default mode.

The Stage 3 reference-mode PNG hashes match Stage 2 for all nine scenes. The default-mode and reference-mode metrics are in the validation archive. Scene 41 registration is discussed in FINAL_VALIDATION_REPORT.md. Its exact reference sampling convention remains unknown.

The page 11 repository URL and student-ID submission naming remain UNVERIFIED. The oral assessment remains UNVERIFIED until conducted. These external steps were intentionally left to the student.
