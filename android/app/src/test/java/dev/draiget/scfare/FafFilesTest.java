package dev.draiget.scfare;

import static org.junit.Assert.*;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.Set;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

import org.junit.Before;
import org.junit.Rule;
import org.junit.Test;
import org.junit.rules.TemporaryFolder;

/** What a download of FAF's files gets, for a phone that holds version 3839 already. */
public class FafFilesTest {
    private static final byte[] INIT = "-- init, the same for 3839 and 3840\n".getBytes(StandardCharsets.UTF_8);

    @Rule public final TemporaryFolder folder = new TemporaryFolder();
    private File faf;
    private final Map<String, Long> published = new LinkedHashMap<>();

    @Before public void install() throws IOException {
        faf = folder.newFolder("faf");
        assertTrue(new File(faf, "bin").mkdirs());
        assertTrue(new File(faf, "gamedata").mkdirs());
        Files.write(new File(faf, "bin/init_faf.lua").toPath(), INIT);
        for (String name : new String[] {"lua", "units", "loc"}) {
            File file = new File(faf, "gamedata/" + name + ".nx2");
            try (ZipOutputStream out = new ZipOutputStream(new FileOutputStream(file))) {
                out.putNextEntry(new ZipEntry(name + ".lua"));
                out.write(name.getBytes(StandardCharsets.UTF_8));
                out.closeEntry();
            }
            published.put(name, file.length());
        }
        GameFiles.writeFaPath(new File(faf, "fa_path.lua"), new File("/sdcard/SCFA/fa"), 3839, "test");
    }

    private FafFiles.Plan plan(int version, String... broken) {
        return FafFiles.plan(faf, version, INIT, published, Set.of(broken));
    }

    @Test public void anotherVersionWithTheSameInitFileComesWhole() {
        // One package changed. The others go in with it, and with the fa_path.lua that names the new version.
        published.put("lua", published.get("lua") + 10L);
        FafFiles.Plan plan = plan(3840);
        assertFalse(plan.inPlace);
        assertEquals(Set.of("lua", "units", "loc"), plan.packages.keySet());
    }

    @Test public void anotherVersionOfTheSameSizesComesWhole() {
        assertFalse(plan(3840).inPlace);
    }

    @Test public void theSameVersionNeedsOnlyWhatIsMissingOrDamaged() throws IOException {
        assertTrue(plan(3839).inPlace);
        assertTrue(plan(3839).packages.isEmpty());

        assertEquals("found by a verification", Set.of("units"),
            plan(3839, "faf/gamedata/units.nx2").packages.keySet());
        assertEquals(Set.of("units"), plan(3839, ".faforever/gamedata/units.nx2").packages.keySet());

        assertTrue(new File(faf, "gamedata/loc.nx2").delete());
        FafFiles.Plan plan = plan(3839);
        assertTrue(plan.inPlace);
        assertEquals(Collections.singletonMap("loc", published.get("loc")), plan.packages);
    }

    @Test public void withoutAVersionOnlyThisVersionsPackagesStay() throws IOException {
        Files.write(new File(faf, "fa_path.lua").toPath(), "damaged".getBytes(StandardCharsets.UTF_8));
        assertTrue(plan(3840).inPlace);
        assertTrue(plan(3840).packages.isEmpty());

        published.put("lua", published.get("lua") + 10L);
        assertFalse("they may be another version's", plan(3840).inPlace);
        assertEquals(published, plan(3840).packages);
    }

    @Test public void aChangedInitFileOrAnUnfinishedImportTakesAllOfIt() throws IOException {
        assertFalse(plan(3839, "faf/bin/init_faf.lua").inPlace);
        assertFalse(FafFiles.plan(faf, 3839, "-- other\n".getBytes(StandardCharsets.UTF_8), published, null).inPlace);
        assertTrue(new File(faf.getPath() + ".whole").mkdirs());
        assertFalse(plan(3839).inPlace);
    }
}
