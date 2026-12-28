"""Small score fixtures for the paired report. No native build needed."""
import runpy
import tempfile
import unittest
from pathlib import Path

report = runpy.run_path(str(Path(__file__).with_name("ear-report.py")))


def track(**changes):
    keys = ("four body floor back half broken lock offbass lead bass kits percs notes unison semitone "
            "out strong echo eligible change figureN figureEcho figureChange a peak aParts peakParts "
            "aWeight peakWeight firstPhrase")
    row = {key: "0" for key in keys.split()}
    row.update(form="a8b8", solo="-", patches="drums", families="drums")
    row.update({name: str(value) for name, value in changes.items()})
    return row


class Paired(unittest.TestCase):
    def test_only_matched_denominators(self):
        a = track(notes=3, unison=3)
        b = track(notes=10, unison=5)
        c = track(notes=50)
        pairs = [(a, b), (a, c), (c, track())]
        log = []
        row = report["analyze"]("house", {"name": "House", "groove": "floor"}, pairs, log)
        self.assertEqual(row["melodyN"], 2)
        self.assertEqual(row["unisonPct_121"], 100)
        self.assertEqual(row["unisonPct_122"], 25)
        self.assertEqual(row["anchorPct_122"], "")
        self.assertEqual(row["distinct_122"], 0)
        self.assertEqual(next(x for x in log if x[1]=="unisonPct")[3], -75)

    def test_no_kit_and_rare_patch(self):
        a = track(body=8, kits=0, firstPhrase=34, patches="flute,piano", families="wind,piano")
        b = track(body=8, kits=2, firstPhrase=34, patches="lead_whistle", families="synth")
        row = report["analyze"]("piano", {"name": "Piano", "groove": "none"}, [(a, b), (a, a)], [])
        self.assertEqual(row["anchorPct_122"], 87.5)
        self.assertEqual(row["markerSongs_122"], 1)
        self.assertEqual(row["flute_122"], 1)
        self.assertEqual(row["whistle_122"], 1)
        self.assertEqual(row["distinct_122"], 1)
        self.assertEqual(row["phrasesN_122"], 2)

    def test_repeated_seed(self):
        with tempfile.TemporaryDirectory() as work:
            path = Path(work)/"input.tsv"
            path.write_text("style\tseed\tpatches\npop\t1\tpiano\npop\t1\tdrums\n", encoding="utf-8")
            with self.assertRaises(ValueError):
                list(report["groups"](path))


if __name__ == "__main__":
    unittest.main()
