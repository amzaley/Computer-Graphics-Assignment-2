"""Independently inspect FFT bins in the saved grayscale baseline PNG."""
import argparse
import numpy as np
from PIL import Image

parser = argparse.ArgumentParser()
parser.add_argument("baseline")
parser.add_argument("--threshold", type=float, default=0.05)
args = parser.parse_args()
image = np.asarray(Image.open(args.baseline).convert("L"), dtype=float)/255
if image.shape[0] != image.shape[1]:
    raise ValueError("Expected square baseline")
n = image.shape[0]
spectrum = np.abs(np.fft.rfft2(image))/image.size
spectrum[0, 0] = 0
peak = spectrum.max()
if peak == 0:
    raise ValueError("Baseline has no AC energy")
y, x = np.where(spectrum >= args.threshold*peak)
print(f"Size: {n}; normalized AC peak: {peak:.9f}")
print(f"Largest significant axis bins: {x.max()}, {np.minimum(y,n-y).max()}")
print("Input PNG is quantized; the FFTW program transforms unquantized samples.")
