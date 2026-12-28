"""Regression tests for the publication checks. No recordings or network."""
import unittest
from report import gate, index, TRAITS


class ReleaseTest(unittest.TestCase):
    def setUp(self):
        self.rows = [dict(style=k, before='70', after='73', check_before='70', check_after='72',
                          audio_before='40', audio_after='41', weighted_before='59.5', weighted_after='61.8',
                          source='acoustic', kind='direct', eligible='1', paired_upper='2')
                     for k in index(TRAITS)]
        self.control = dict(styles=150, balanced=.61, p=.004)

    def test_valid(self):
        self.assertEqual(gate(self.rows, self.control)[1]['count'], 38)

    def test_invalid_bounds_and_controls(self):
        for value in ('nan', 'inf', '-inf'):
            with self.subTest(value=value), self.assertRaisesRegex(ValueError, 'paired bound'):
                gate([dict(self.rows[0], paired_upper=value)] + self.rows[1:], self.control)
        for update in (dict(balanced=1.1), dict(p=-0.1)):
            with self.assertRaisesRegex(ValueError, 'reference validation'):
                gate(self.rows, dict(self.control, **update))

    def test_nonselected_direct_audio_matters(self):
        self.rows[0].update(eligible='0', audio_after='nan', weighted_before='', weighted_after='')
        with self.assertRaisesRegex(ValueError, 'direct audio'):
            gate(self.rows, dict(self.control, styles=149))

    def test_missing_genre(self):
        with self.assertRaises(ValueError):
            gate(self.rows[:-1], self.control)

    def test_single_drop_despite_average(self):
        self.rows[-1].update(after='66', weighted_after='57.25')
        with self.assertRaisesRegex(ValueError, self.rows[-1]['style']):
            gate(self.rows, self.control)

    def test_no_lift_in_weakest(self):
        for row in self.rows[:38]:
            row.update(after='70', weighted_after='59.85')
        with self.assertRaisesRegex(ValueError, 'weakest38'):
            gate(self.rows, self.control)

    def test_unreliable_references(self):
        self.control['p'] = .13
        with self.assertRaisesRegex(ValueError, 'reference validation'):
            gate(self.rows, self.control)

    def test_unjustified_weights(self):
        self.rows[-1].update(eligible='0')
        with self.assertRaisesRegex(ValueError, 'Unvalidated'):
            gate(self.rows, self.control)


if __name__ == '__main__':
    unittest.main()
