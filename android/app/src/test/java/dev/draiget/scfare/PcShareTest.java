package dev.draiget.scfare;

import static org.junit.Assert.*;

import java.io.File;
import java.io.IOException;

import org.junit.Rule;
import org.junit.Test;
import org.junit.rules.TemporaryFolder;

public class PcShareTest {
    @Rule public final TemporaryFolder folder = new TemporaryFolder();

    @Test public void anEmptyFileArrivesToo() throws IOException {
        // Nobody is asked for it: there is nothing to take but its name.
        File out = new File(folder.getRoot(), "hook.lua");
        long[] heard = {-1};
        PcShare.fetchOnce("http://192.0.2.7/none", 0, out, bytes -> heard[0] = bytes, () -> false);
        assertTrue(out.isFile());
        assertEquals(0, heard[0]);
        PcShare.fetchOnce("http://192.0.2.7/none", 0, out, bytes -> {}, () -> false);
        assertTrue("again, after a transfer that broke off", out.isFile());
    }
}
