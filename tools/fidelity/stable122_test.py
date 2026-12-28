import unittest
import numpy as np
from references import AUDIO, GROUPS, stable_acoustic, transform


class AcousticProfile(unittest.TestCase):
    def setUp(self):
        self.data=[dict(zip(AUDIO,np.arange(1.,18.)+j)) for j in range(20)]

    def test_bad_field_cannot_affect_corrected_matrix(self):
        expected=stable_acoustic(self.data)(self.data)
        missing=[{k:v for k,v in row.items() if k!='pulse'} for row in self.data]
        corrupted=[dict(r,pulse='unknown') for r in self.data]
        np.testing.assert_array_equal(expected,stable_acoustic(corrupted)(missing))
        np.testing.assert_array_equal(expected,stable_acoustic(missing)(corrupted))
        self.assertEqual(expected.shape,(20,18))
        self.assertFalse(expected[:,9].any())

    def test_unchanged_nonrhythmic_dimensions(self):
        old=transform(self.data,GROUPS)(self.data)
        new=stable_acoustic(self.data)(self.data)
        unaffected=[i for i in range(old.shape[1]) if i not in (8,9,10,17)]
        np.testing.assert_array_equal(old[:,unaffected],new[:,unaffected])
        np.testing.assert_allclose(new[:,[8,10,17]],old[:,[8,10,17]]*np.sqrt(3/2))

    def test_octave_equivalence(self):
        project=stable_acoustic(self.data)
        np.testing.assert_allclose(project(self.data),project([dict(r,tempo=2*r['tempo']) for r in self.data]),atol=1.e-13)


if __name__=='__main__':
    unittest.main()
