package rs64.app;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;

public final class RomStore {
    public static final String ROM_NAME = "rogue_squadron.z64";
    public static final String ROM_SHA1 = "ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d";
    public static final long ROM_SIZE = 16L * 1024 * 1024;

    public enum State { READY, MISSING }

    public enum Status { OK, WRONG_ROM }

    public static final class Result {
        public final Status status;
        public final String expectedSha1;
        public final String actualSha1;
        public final long bytes;

        Result(Status status, String expectedSha1, String actualSha1, long bytes) {
            this.status = status;
            this.expectedSha1 = expectedSha1;
            this.actualSha1 = actualSha1;
            this.bytes = bytes;
        }

        public boolean ok() {
            return status == Status.OK;
        }
    }

    final String expectedSha1;
    final long size;

    public RomStore() {
        this(ROM_SHA1, ROM_SIZE);
    }

    RomStore(String expectedSha1, long size) {
        this.expectedSha1 = expectedSha1;
        this.size = size;
    }

    public static File romFile(File dir) {
        return new File(dir, ROM_NAME);
    }

    private static File partFile(File dir) {
        return new File(dir, ROM_NAME + ".part");
    }

    private static File stampFile(File dir) {
        return new File(dir, ROM_NAME + ".sha1");
    }

    private static File stampPartFile(File dir) {
        return new File(dir, ROM_NAME + ".sha1.part");
    }

    public State check(File dir) {
        File rom = romFile(dir);
        File stamp = stampFile(dir);
        if (!rom.isFile() || rom.length() != size || !stamp.isFile()) {
            return State.MISSING;
        }
        try {
            String text = new String(Files.readAllBytes(stamp.toPath()), StandardCharsets.US_ASCII).trim();
            return text.equals(expectedSha1) ? State.READY : State.MISSING;
        } catch (IOException e) {
            return State.MISSING;
        }
    }

    public Result install(InputStream in, File dir) throws IOException {
        File part = partFile(dir);
        boolean placed = false;
        try {
            forget(dir);
            MessageDigest digest = sha1();
            long total = 0;
            try (FileOutputStream out = new FileOutputStream(part)) {
                byte[] buffer = new byte[1 << 16];
                int n;
                while ((n = in.read(buffer)) > 0) {
                    total += n;
                    if (total > size) {
                        return new Result(Status.WRONG_ROM, expectedSha1, null, total);
                    }
                    digest.update(buffer, 0, n);
                    out.write(buffer, 0, n);
                }
                out.getFD().sync();
            }
            String actual = hex(digest.digest());
            if (total != size || !actual.equals(expectedSha1)) {
                return new Result(Status.WRONG_ROM, expectedSha1, actual, total);
            }
            Files.move(part.toPath(), romFile(dir).toPath(), StandardCopyOption.REPLACE_EXISTING,
                StandardCopyOption.ATOMIC_MOVE);
            File stampPart = stampPartFile(dir);
            try (FileOutputStream out = new FileOutputStream(stampPart)) {
                out.write((expectedSha1 + "\n").getBytes(StandardCharsets.US_ASCII));
                out.getFD().sync();
            }
            Files.move(stampPart.toPath(), stampFile(dir).toPath(), StandardCopyOption.REPLACE_EXISTING,
                StandardCopyOption.ATOMIC_MOVE);
            placed = true;
            return new Result(Status.OK, expectedSha1, actual, total);
        } finally {
            if (!placed) {
                forget(dir);
            }
        }
    }

    public void forget(File dir) {
        stampFile(dir).delete();
        stampPartFile(dir).delete();
        romFile(dir).delete();
        partFile(dir).delete();
    }

    private static MessageDigest sha1() {
        try {
            return MessageDigest.getInstance("SHA-1");
        } catch (NoSuchAlgorithmException e) {
            throw new IllegalStateException(e);
        }
    }

    private static String hex(byte[] bytes) {
        StringBuilder s = new StringBuilder(bytes.length * 2);
        for (byte b : bytes) {
            s.append(Character.forDigit((b >> 4) & 0xf, 16)).append(Character.forDigit(b & 0xf, 16));
        }
        return s.toString();
    }
}
