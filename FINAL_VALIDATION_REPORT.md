# Final validation report

## Scope

Stage 3 began from local commit ca378ae. The assignment and existing code and evidence were reviewed. The changes preserve the camera geometry and optical algorithms, add independent inside-glass and total-internal-reflection tests, and clarify checker lighting. The default follows the diffuse-only instruction. The optional reference mode reproduces the sample color function. Development logs and placeholder submission files were removed from the source tree. No repository was published and no assignment was submitted.

## Tests and build

- Release CMake/Ninja, GCC 16.2.0, C++17 and FFTW enabled built successfully. CTest passed 2/2. Node camera tests and Python metric tests passed 2/2.
- A separate Debug build with undefined-behavior sanitization and trap on error passed CTest 2/2. All nine reference-mode PNGs matched Release byte for byte.
- AddressSanitizer configuration failed at link time because the installed MinGW toolchain lacks libasan. No other compatible compiler was found on PATH or in the installed MSYS2 toolchains. No system changes were made. Heap safety remains unverified by ASan.
- The clean warning build reported conversion warnings in the bundled stb header. The project-authored C++ code produced no warnings under the tested flags. The third-party header was retained intact.
- The final source checkout and archive checks are recorded in the validation archive. Other operating systems and compilers were not tested.

## Image comparison

All nine scenes were rendered at 1000 × 1000 in both checker lighting modes. Each reference-mode PNG matched its Stage 2 counterpart by SHA-256. The validation archive contains both sets of reference, render, side-by-side and absolute-difference images. MAE and RMSE use RGB values on the 0–255 scale. SSIM averages three channels using an 11 × 11 Gaussian window, sigma 1.5, population covariance and a five-pixel border crop. No assignment similarity threshold was supplied.

| Scene | Reference MAE | Reference RMSE | Reference SSIM | Diffuse MAE | Diffuse RMSE | Diffuse SSIM |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 1.373680 | 10.307335 | 0.95181475 | 9.428111 | 19.279600 | 0.93451429 |
| 2 | 0.456108 | 4.972201 | 0.98213073 | 0.456108 | 4.972201 | 0.98213073 |
| 21 | 1.307077 | 9.326203 | 0.94846230 | 1.307077 | 9.326203 | 0.94846230 |
| 3 | 1.291617 | 8.299008 | 0.94151193 | 4.225315 | 10.627104 | 0.92827301 |
| 4 | 2.043573 | 12.242112 | 0.92665055 | 5.296274 | 14.056575 | 0.91844098 |
| 41 | 6.900728 | 24.168332 | 0.76863526 | 10.837784 | 23.935824 | 0.76598423 |
| 5 | 0.354703 | 3.836262 | 0.99034738 | 0.354703 | 3.836262 | 0.99034738 |
| 51 | 0.220637 | 3.606402 | 0.99388630 | 0.220637 | 3.606402 | 0.99388630 |
| 6 | 2.069927 | 12.993563 | 0.93144207 | 11.179518 | 21.424630 | 0.91226869 |

Thin silhouettes, shadows, projected checker edges and refracted detail account for visible differences. The assignment page 3 says to halve diffuse color on dark squares. Its sample color function also changes the material color used for ambient. The default keeps ambient unchanged. Reference mode scales both ambient and diffuse and follows the sample's negative-coordinate boundary convention. Specular remains independent. World x/y projection follows the sample; it may stretch on tilted planes. The optional planar mode uses orthonormal tangent coordinates for physical squares.

### Scene 41 registration

The plane is -y-z-8.5=0. With eye (0,1,3), screen distance 1.5 and the unnormalized direction (2u-1,1-2v,-1.5), intersection gives t=12.5/(0.5+2v). The checker phase therefore changes rapidly near the top of the image. A subpixel change in screen coordinates can move the hit across a cell boundary.

The diagnostic probe uses offsets (0,2) in place of pixel centers (0.5,0.5). For Scene 41 it measured MAE 0.492682, RMSE 3.149949 and SSIM 0.99456733. In an inferred top-quarter checker mask, 244750 pixels gave agreement 0.730456 for centers and 0.996846 for the probe. The mask is estimated from image ratios and centered predictions, which limits its independence. The result supports a systematic registration difference. The original reference generator is unavailable, so its exact sampling convention remains unproven. The probe is diagnostic only. Pixel centers remain the general rendering rule.

## WebGL

The shader compiled and linked in the in-app WebGL2 browser. Eleven framebuffer checks passed, including oblique entry and exit, exit from inside, bounded total internal reflection, shadows, mirror and glass paths, and five versus six optical steps. The GL error was 0. Earlier live UI checks observed WASD, Space, Shift and P toggling. The debug FPS counter measures animation callbacks, with observations ranging from about 1 to 144 FPS. GPU completion time was not measured.

The in-app browser rejected pointer lock with a root-document warning. Physical mouse-look remains UNVERIFIED. The exact desktop verification steps are in CODE_WALKTHROUGH.md. Camera rotation unit tests passed.

## FFTW

The experiment used an actual FFTW3 real-to-complex 2D transform of a 1024² checker-only ray-traced baseline over two world units per axis. The threshold is 5% of the strongest non-DC magnitude. At square width 0.5 the largest significant axis bins were 38,38. Twice the largest bin gives a practical bound of 76 samples per axis, and the program selects 128². Reconstruction MAE was 0.00775146, RMSE 0.0357599 and shared-bin relative magnitude error 0.0105747. At width 0.25 the bins were 76,76, the bound 152 and the selection 256². MAE was 0.00775146, RMSE 0.0349147 and spectral error 0.0101587.

An ideal checker has infinitely many harmonics. The threshold estimates a useful cutoff and does not establish a lossless Nyquist rate. The fundamental is bin 2 at width 0.5. The 19th odd harmonic at bin 38 has approximately 1/19 of the fundamental amplitude along a fundamental cross-section. Finite sampling and leakage affect measured bins. Periodic bilinear reconstruction smooths edges and cannot recover discarded frequencies.

## Remaining items

Physical pointer lock, hardware GPU timing, ASan and other toolchains remain unverified. The exact source of reference registration is unknown. Repository URL, student-ID filename and oral assessment await the student’s eventual submission and defense.
