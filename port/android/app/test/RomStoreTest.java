package rs64.app;

import java.io.ByteArrayInputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.security.MessageDigest;
import java.util.Arrays;

public class RomStoreTest {
    static int failures;

    static void expect(boolean ok, String what) {
        if (!ok) {
            failures++;
            System.out.println("FAIL: " + what);
        }
    }

    static String sha1(byte[] data) throws Exception {
        byte[] d = MessageDigest.getInstance("SHA-1").digest(data);
        StringBuilder s = new StringBuilder();
        for (byte b : d) {
            s.append(String.format("%02x", b & 0xff));
        }
        return s.toString();
    }

    static byte[] rom(int size) {
        byte[] b = new byte[size];
        for (int i = 0; i < size; i++) {
            b[i] = (byte) (i * 31 + 7);
        }
        return b;
    }

    static File freshDir() throws IOException {
        return Files.createTempDirectory("romstore").toFile();
    }

    static String[] names(File dir) {
        String[] n = dir.list();
        Arrays.sort(n);
        return n;
    }

    static void write(File f, byte[] data) throws IOException {
        try (FileOutputStream out = new FileOutputStream(f)) {
            out.write(data);
        }
    }

    static class BreakingStream extends InputStream {
        final byte[] data;
        final int breakAt;
        int pos;

        BreakingStream(byte[] data, int breakAt) {
            this.data = data;
            this.breakAt = breakAt;
        }

        @Override
        public int read() throws IOException {
            if (pos >= breakAt) {
                throw new IOException("the provider went away");
            }
            return pos < data.length ? data[pos++] & 0xff : -1;
        }

        @Override
        public int read(byte[] b, int off, int len) throws IOException {
            if (pos >= breakAt) {
                throw new IOException("the provider went away");
            }
            int n = Math.min(Math.min(len, breakAt - pos), data.length - pos);
            if (n <= 0) {
                return -1;
            }
            System.arraycopy(data, pos, b, off, n);
            pos += n;
            return n;
        }
    }

    static void installRightRom() throws Exception {
        byte[] data = rom(4096);
        RomStore store = new RomStore(sha1(data), data.length);
        File dir = freshDir();
        RomStore.Result r = store.install(new ByteArrayInputStream(data), dir);
        expect(r.ok(), "installRightRom: result ok");
        expect(store.check(dir) == RomStore.State.READY, "installRightRom: READY");
        File placed = new File(dir, RomStore.ROM_NAME);
        expect(Arrays.equals(Files.readAllBytes(placed.toPath()), data), "installRightRom: copy matches");
        expect(!new File(dir, RomStore.ROM_NAME + ".part").exists(), "installRightRom: no temporary file");
    }

    static void installWrongRom() throws Exception {
        byte[] data = rom(4096);
        byte[] other = rom(4096);
        other[100] ^= 1;
        RomStore store = new RomStore(sha1(data), data.length);
        File dir = freshDir();
        RomStore.Result r = store.install(new ByteArrayInputStream(other), dir);
        expect(!r.ok(), "installWrongRom: not ok");
        expect(r.status == RomStore.Status.WRONG_ROM, "installWrongRom: WRONG_ROM");
        expect(sha1(data).equals(r.expectedSha1), "installWrongRom: expected sha1 reported");
        expect(sha1(other).equals(r.actualSha1), "installWrongRom: actual sha1 reported");
        expect(names(dir).length == 0, "installWrongRom: nothing left in the directory");
        expect(store.check(dir) == RomStore.State.MISSING, "installWrongRom: MISSING");
    }

    static void installTruncatedStream() throws Exception {
        byte[] data = rom(4096);
        RomStore store = new RomStore(sha1(data), data.length);
        File dir = freshDir();
        boolean threw = false;
        try {
            store.install(new BreakingStream(data, 2048), dir);
        } catch (IOException e) {
            threw = true;
        }
        expect(threw, "installTruncatedStream: the read error reaches the caller");
        expect(names(dir).length == 0, "installTruncatedStream: nothing left in the directory");
        expect(store.check(dir) == RomStore.State.MISSING, "installTruncatedStream: MISSING");
    }

    static void installShortFile() throws Exception {
        byte[] data = rom(4096);
        RomStore store = new RomStore(sha1(data), data.length);
        File dir = freshDir();
        RomStore.Result r = store.install(new ByteArrayInputStream(Arrays.copyOf(data, 1000)), dir);
        expect(r.status == RomStore.Status.WRONG_ROM, "installShortFile: WRONG_ROM");
        expect(names(dir).length == 0, "installShortFile: nothing left in the directory");
    }

    static void installTooLarge() throws Exception {
        byte[] data = rom(4096);
        RomStore store = new RomStore(sha1(data), data.length);
        File dir = freshDir();
        byte[] big = rom(4096 * 4);
        System.arraycopy(data, 0, big, 0, data.length);
        RomStore.Result r = store.install(new BreakingStream(big, data.length + 1024), dir);
        expect(r.status == RomStore.Status.WRONG_ROM, "installTooLarge: WRONG_ROM without reading the rest");
        expect(r.actualSha1 == null, "installTooLarge: no sha1 for a file over the size");
        expect(names(dir).length == 0, "installTooLarge: nothing left in the directory");
    }

    static void checkIgnoresLeftoverTemp() throws Exception {
        byte[] data = rom(4096);
        RomStore store = new RomStore(sha1(data), data.length);
        File dir = freshDir();
        write(new File(dir, RomStore.ROM_NAME + ".part"), data);
        expect(store.check(dir) == RomStore.State.MISSING, "checkIgnoresLeftoverTemp: MISSING");
    }

    static void checkDistrustsUnstampedCopy() throws Exception {
        byte[] data = rom(4096);
        RomStore store = new RomStore(sha1(data), data.length);
        File dir = freshDir();
        write(new File(dir, RomStore.ROM_NAME), data);
        expect(store.check(dir) == RomStore.State.MISSING, "checkDistrustsUnstampedCopy: MISSING");
    }

    static void checkDistrustsOtherRule() throws Exception {
        byte[] data = rom(4096);
        RomStore old = new RomStore(sha1(data), data.length);
        File dir = freshDir();
        expect(old.install(new ByteArrayInputStream(data), dir).ok(), "checkDistrustsOtherRule: old install ok");
        RomStore changed = new RomStore("0000000000000000000000000000000000000000", data.length);
        expect(changed.check(dir) == RomStore.State.MISSING, "checkDistrustsOtherRule: MISSING under a new sha1");
    }

    static void checkNoticesChangedSize() throws Exception {
        byte[] data = rom(4096);
        RomStore store = new RomStore(sha1(data), data.length);
        File dir = freshDir();
        expect(store.install(new ByteArrayInputStream(data), dir).ok(), "checkNoticesChangedSize: install ok");
        write(new File(dir, RomStore.ROM_NAME), Arrays.copyOf(data, 100));
        expect(store.check(dir) == RomStore.State.MISSING, "checkNoticesChangedSize: MISSING");
    }

    static void installReplacesOldCopy() throws Exception {
        byte[] data = rom(4096);
        RomStore store = new RomStore(sha1(data), data.length);
        File dir = freshDir();
        write(new File(dir, RomStore.ROM_NAME), rom(10));
        write(new File(dir, RomStore.ROM_NAME + ".part"), rom(20));
        expect(store.install(new ByteArrayInputStream(data), dir).ok(), "installReplacesOldCopy: ok");
        expect(store.check(dir) == RomStore.State.READY, "installReplacesOldCopy: READY");
        expect(Arrays.equals(Files.readAllBytes(new File(dir, RomStore.ROM_NAME).toPath()), data),
            "installReplacesOldCopy: copy matches");
    }

    static void forgetRemovesCopy() throws Exception {
        byte[] data = rom(4096);
        RomStore store = new RomStore(sha1(data), data.length);
        File dir = freshDir();
        expect(store.install(new ByteArrayInputStream(data), dir).ok(), "forgetRemovesCopy: install ok");
        new File(dir, "save").mkdir();
        store.forget(dir);
        expect(store.check(dir) == RomStore.State.MISSING, "forgetRemovesCopy: MISSING");
        String[] left = names(dir);
        expect(left.length == 1 && left[0].equals("save"), "forgetRemovesCopy: only the save directory left");
    }

    static void realRuleIsTheUsaRom() {
        RomStore store = new RomStore();
        expect(store.expectedSha1.equals("ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d"), "realRuleIsTheUsaRom: sha1");
        expect(store.size == 16777216, "realRuleIsTheUsaRom: 16 MiB");
    }

    public static void main(String[] args) throws Exception {
        installRightRom();
        installWrongRom();
        installTruncatedStream();
        installShortFile();
        installTooLarge();
        checkIgnoresLeftoverTemp();
        checkDistrustsUnstampedCopy();
        checkDistrustsOtherRule();
        checkNoticesChangedSize();
        installReplacesOldCopy();
        forgetRemovesCopy();
        realRuleIsTheUsaRom();
        if (failures > 0) {
            System.out.println(failures + " checks failed");
            System.exit(1);
        }
        System.out.println("RomStoreTest: all passed");
    }
}
