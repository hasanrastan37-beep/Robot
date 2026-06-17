/*
 * ConfigManager.java – Reads and writes bot.conf properties.
 * Usage: java ConfigManager [get key] [set key value]
 */
import java.io.*;
import java.util.Properties;

public class ConfigManager {
    private static final String FILE = "bot.conf";

    public static Properties load() throws IOException {
        Properties p = new Properties();
        File f = new File(FILE);
        if (f.exists()) {
            try (InputStream in = new FileInputStream(f)) { p.load(in); }
        }
        p.putIfAbsent("player.name", "Commander");
        p.putIfAbsent("ai.mock", "true");
        p.putIfAbsent("default.level", "1");
        p.putIfAbsent("server.port", "9999");
        return p;
    }

    public static void save(Properties p) throws IOException {
        try (OutputStream out = new FileOutputStream(FILE)) {
            p.store(out, "Entertainment Robot Config");
        }
    }

    public static void main(String[] args) {
        if (args.length == 0) {
            System.out.println("Usage: get <key> | set <key> <value>");
            return;
        }
        try {
            Properties p = load();
            switch (args[0]) {
                case "get":
                    System.out.println(p.getProperty(args[1], "null"));
                    break;
                case "set":
                    p.setProperty(args[1], args[2]);
                    save(p);
                    System.out.println("OK");
                    break;
                default:
                    System.err.println("Unknown action");
            }
        } catch (Exception e) {
            System.err.println("Error: " + e.getMessage());
        }
    }
}
