"""Tests for shared_fields.py: python -m unittest discover -s .github/scripts -p "test_shared_fields.py"."""
import unittest

import shared_fields as checker


class CheckLine(unittest.TestCase):
    def refused(self, line):
        return checker.check_line(line) is not None

    def test_direct_writes_are_refused(self):
        for line in ("unit->mUnitVarDat.mUnitStates |= kBit;",
                     "  mUnit->mUnitVarDat.mUnitStates &= ~(1ull << UNITSTATE_Attacking);",
                     "VarDat().mUnitStates ^= mask;",
                     "mUnitStates = other.mUnitStates;",
                     "data.mUnitStates = mUnitStates;",
                     "unit->mVarDat.mUsingAltFootprint = 1u;",
                     "mVarDat.mUsingAltFootprintSecondary=enabled;",
                     "if (x) { unit->mUnitVarDat.mUnitStates |= kBit; }",
                     "++unit->mVarDat.mUsingAltFootprint;",
                     "mUnitStates <<= 1;"):
            with self.subTest(line=line):
                self.assertTrue(self.refused(line))

    def test_the_helper_and_reads_pass(self):
        for line in ("SIM_SharedWrite(unit->mUnitVarDat.mUnitStates, unit->mUnitVarDat.mUnitStates | kBit);",
                     "moho::SIM_SharedWrite(mUnitStates, other.mUnitStates);",
                     "return (SIM_SharedRead(mUnitVarDat.mUnitStates) & bit) != 0u;",
                     "const bool same = a.mUnitStates == b.mUnitStates;",
                     "if (unit->mUnitVarDat.mUnitStates != 0u) {",
                     "const std::uint64_t states = unit->mUnitVarDat.mUnitStates;",
                     "archive->WriteInt64(static_cast<std::int64_t>(mUnitStates));",
                     "if (mUnitStates <= limit || mUnitStates >= other) {",
                     "    // mUnitStates |= kBit; is what the binary does"):
            with self.subTest(line=line):
                self.assertFalse(self.refused(line))

    def test_declarations_are_not_writes(self):
        self.assertFalse(self.refused("    std::uint64_t mUnitStates = 0;"))
        self.assertFalse(self.refused("    std::uint8_t mUsingAltFootprint = 0;"))
        self.assertFalse(self.refused("  std::uint8_t mUsingAltFootprintSecondary{};"))

    def test_only_sim_code_is_covered(self):
        self.assertTrue(checker.applies_to("src/moho/unit/CUnitMotion.cpp"))
        self.assertFalse(checker.applies_to("src/remote/FrameBuilder.cpp"))
        self.assertFalse(checker.applies_to("src/moho/sim/SimSharedField.h"))


if __name__ == "__main__":
    unittest.main()
