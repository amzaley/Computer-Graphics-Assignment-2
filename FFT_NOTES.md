# Checkerboard sampling experiment

The program traces a plane-only scene over a two-world-unit square, transforms the baseline with FFTW, selects a practical sampling rate, traces the sparse image and transforms it again. It reconstructs the baseline grid with periodic bilinear interpolation and compares shared frequency-bin magnitudes.

The strongest non-DC magnitude defines the relative threshold. The maximum absolute x and y bins above the threshold give the practical Nyquist bound in samples per two-unit axis. The program selects a power of two strictly above that bound, capped at the baseline size. A cap can prevent the requested bound from being met.

At scale 0.5, baseline 1024² and threshold 0.05, the largest significant bins were 38 and 38. The bound was 76 and the selected rate 128². Reconstruction MAE was 0.00775146, RMSE 0.0357599, and shared-bin relative magnitude error 0.0105747. At scale 0.25 the bins were 76 and 76, with 256² selected.

An ideal checker is discontinuous and has infinitely many harmonics. Its fundamental axis bin here is 2. The 19th odd harmonic is bin 38 and has about 5.26% of the fundamental amplitude along a fundamental cross-section. The 21st is bin 42 and has about 4.76%. The threshold is a practical choice. Finite sampling, phase and leakage can change the observed bins. Bilinear interpolation smooths edges and cannot recover discarded frequencies.
