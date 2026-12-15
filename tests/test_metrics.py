"""Analytical checks for the image metric implementation."""
import unittest
import numpy as np
from audit_compare import ssim_rgb


class MetricsTest(unittest.TestCase):
    def test_identity(self):
        image = np.random.default_rng(1).uniform(0, 255, (32, 32, 3))
        self.assertAlmostEqual(ssim_rgb(image, image), 1.0, places=12)

    def test_constant_images(self):
        a = np.full((32, 32, 3), 50.0)
        b = np.full((32, 32, 3), 100.0)
        expected = (2*50*100+2.55**2)/(50**2+100**2+2.55**2)
        self.assertAlmostEqual(ssim_rgb(a, b), expected, places=10)


if __name__ == "__main__":
    unittest.main()
