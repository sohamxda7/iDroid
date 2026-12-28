# SPDX-License-Identifier: GPL-3.0-or-later
import unittest

import ab_report


def rows(*boots, state="valid"):
    return [dict(arm=arm, boot=str(n), drag=str(d), fps=str(f), p95="-", gpu_ms="-", state=state)
            for n, (arm, fps) in enumerate(boots) for d, f in enumerate(fps)]


class Report(unittest.TestCase):
    def fps(self, data):
        return ab_report.report(data).splitlines()[1]

    def test_a_gain_needs_every_boot_apart(self):
        apart = rows(*[("A", [40 + n, 41 + n]) for n in range(4)], *[("B", [50 + n, 51 + n]) for n in range(4)])
        self.assertTrue(self.fps(apart).endswith("-> B is better"))
        self.assertIn("beyond noise", self.fps(rows(("A", [40]), ("B", [50]), ("B", [41]), ("A", [42]))))

    def test_two_boots_an_arm_are_a_hint(self):
        self.assertIn("a hint that B is better", self.fps(rows(("A", [40]), ("B", [50]), ("B", [51]), ("A", [42]))))

    def test_a_loss_is_said(self):
        self.assertEqual(ab_report.verdict([50, 51, 52, 53], [40, 41, 42, 43], 1), "B is worse")

    def test_smaller_is_better_for_times(self):
        self.assertEqual(ab_report.verdict([20, 21, 22, 23], [10, 11, 12, 13], -1), "B is better")
        self.assertEqual(ab_report.verdict([10, 11, 12, 13], [20, 21, 22, 23], -1), "B is worse")

    def test_invalid_runs_give_no_answer_rather_than_no_change(self):
        data = rows(("A", [40]), ("A", [42])) + rows(("B", [50]), ("B", [51]), state="hot")
        self.assertIn("no answer", self.fps(data))
        self.assertIn("2 invalid: hot", ab_report.report(data))

    def test_one_bad_drag_does_not_move_its_boot(self):
        self.assertEqual(ab_report.boots(rows(("A", [40, 41, 5])), "A", "fps"), [40])


if __name__ == "__main__":
    unittest.main()
