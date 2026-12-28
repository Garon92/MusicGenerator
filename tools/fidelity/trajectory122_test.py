import unittest
from trajectory122 import shape


class Order(unittest.TestCase):
    @staticmethod
    def song(parts):
        return [dict(section=x,bars=1,weight=y,voices=0,seconds=t) for x,y,t in parts]

    def test_reverse(self):
        rows=self.song([('i',28,40),('a',1,5),('b',2,3),('a',2,5),('b',4,3),('o',.3,25)])
        centre,lift,returns=shape(rows,'chorus')
        self.assertAlmostEqual(lift,1.5)
        self.assertEqual(returns,2)
        backwards,_,rev=shape(rows[::-1],'chorus')
        self.assertGreater(centre,0)
        self.assertAlmostEqual(centre,-backwards)
        self.assertEqual(rev,-2)
        self.assertEqual(shape(rows[1:-1],'chorus'),(centre,lift,returns))

    def test_no_assumption_of_chorus(self):
        rows=self.song([('a',5,4),('b',1,1),('d',3,2)])
        _,lift,last=shape(rows,'build')
        self.assertEqual(lift,-2)
        self.assertIsNone(last)
        self.assertEqual(shape(rows,'soloist')[1:],(None,None))
        self.assertEqual(shape(rows,'movement')[1:],(None,None))

    def test_no_reuse_of_verse_or_assumption_on_order(self):
        rows=self.song([('b',6,1),('a',2,2),('b',3,3),('b',4,4)])
        self.assertEqual(shape(rows,'chorus')[1:],(1,-2))
        with self.assertRaises(ValueError):
            shape(self.song([('i',4,2)]),'chorus')

if __name__=='__main__':
    unittest.main()
