package dev.draiget.scfare;

import static org.junit.Assert.*;

import java.io.File;
import java.io.IOException;

import org.junit.Rule;
import org.junit.Test;
import org.junit.rules.TemporaryFolder;

public class PhoneModsTest {
    private static final String OWN = "Documents/My Games/Gas Powered Games/Supreme Commander Forged Alliance/mods";

    @Rule public final TemporaryFolder home = new TemporaryFolder();

    private void make(String folder) {
        assertTrue(new File(home.getRoot(), folder).mkdirs());
    }

    private void list() throws IOException {
        make("shared-mods");
        assertTrue(new File(home.getRoot(), "shared-mods/list.json").createNewFile());
    }

    @Test public void aModCountsWhereverItIs() {
        assertFalse(PhoneMods.any(home.getRoot()));
        make(OWN);
        assertFalse("the game makes the folder without a mod in it", PhoneMods.any(home.getRoot()));
        make(OWN + "/Hud");
        assertTrue(PhoneMods.any(home.getRoot()));
    }

    @Test public void theListOfATransferThatBrokeOffIsNoMod() throws IOException {
        list();
        assertFalse(PhoneMods.any(home.getRoot()));
        make("shared-mods/Hud");
        assertTrue(PhoneMods.any(home.getRoot()));
    }

    @Test public void thePlayersOwnLeftAsideCounts() {
        make("shared-mods.replaced/Hud");
        assertTrue(PhoneMods.any(home.getRoot()));
    }

    @Test public void aStoppedTransferGoesOnWithTheModsAsItBegan() {
        // The link opened again: the mods on the phone now are the ones its transfer brought.
        PcShare.Unfinished took = new PcShare.Unfinished("192.0.2.7", 47625, "123456", true);
        assertTrue(PcShare.Unfinished.withMods(took, "192.0.2.7", "123456", false));
        PcShare.Unfinished left = new PcShare.Unfinished("192.0.2.7", 47625, "123456", false);
        assertFalse(PcShare.Unfinished.withMods(left, "192.0.2.7", "123456", true));
        // Another computer's, or a share started again: a transfer of its own.
        for (boolean anew : new boolean[] {false, true}) {
            assertEquals(anew, PcShare.Unfinished.withMods(took, "192.0.2.8", "123456", anew));
            assertEquals(anew, PcShare.Unfinished.withMods(left, "192.0.2.7", "654321", anew));
            assertEquals(anew, PcShare.Unfinished.withMods(null, "192.0.2.7", "123456", anew));
        }
    }

    @Test public void waitingModsGiveWayOnlyToAModThatIsInWhole() throws IOException {
        // Nothing waits: the list alone goes in, so the launcher names what didn't come along.
        assertTrue(PhoneMods.replaces(home.getRoot(), false, false));
        assertFalse("the computer went away during the first mod", PhoneMods.replaces(home.getRoot(), false, true));
        list();
        make("shared-mods/Hud");
        assertFalse(PhoneMods.replaces(home.getRoot(), false, false));
        assertFalse(PhoneMods.replaces(home.getRoot(), false, true));
        assertTrue(PhoneMods.replaces(home.getRoot(), true, false));
        assertTrue("the ones before it are in", PhoneMods.replaces(home.getRoot(), true, true));
    }
}
