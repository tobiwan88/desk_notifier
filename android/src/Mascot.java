package de.desknotifier;

import android.graphics.Bitmap;
import android.graphics.drawable.BitmapDrawable;
import android.widget.TextView;
import java.util.Locale;

// Each row is the left half of a 24-pixel sprite, mirrored around the nose.
enum Mascot {
    STAG("Hirsch",
        "..##..##....",
        ".#aa##aa#...",
        ".#aa##aa#...",
        ".#aa##aa#...",
        "..#aaaaa#...",
        "...####aa#..",
        ".####..#aa##",
        "#bbbb##bbbbb",
        "#bppbbbbchbb",
        ".#ppbbhcbbbb",
        "..##bbbbbbbb",
        "...#bb##bbbb",
        "...#bbW#bbcc",
        "...#bb##bccc",
        "...#brrbcc##",
        "....#bbccc##",
        "....#bcccccc",
        ".....##ccccc",
        ".......#####"),
    SQUIRREL("Eichhörnchen",
        "...#........",
        "...##.#.....",
        "...#o##.....",
        "...#oo#.....",
        "..#oppo#####",
        "..#oppoooooo",
        "...#ooooohho",
        "...#oohhoooo",
        "...#oooooooo",
        "...#oo##oooo",
        "..#oooW#oocc",
        ".#ocoo##occ#",
        ".#occrrccc##",
        ".#occccccccc",
        "..#occcccc##",
        "...#occccc#W",
        "....##cccc#W",
        "......######"),
    BUNNY("Hase",
        "....###.....",
        "...#ccc#....",
        "...#cpc#....",
        "...#cpc#....",
        "...#cpc#....",
        "...#cpc#....",
        "...#cpc#....",
        "...#ccc#####",
        "...#cccccccc",
        "..#ccccccccc",
        "..#ccccccccc",
        "..#ccc##cccc",
        ".#ccccW#cccc",
        ".#cccc##cccp",
        ".#ccrrcccccp",
        "..#ccccccc#c",
        "...#cccccccc",
        "....##cccccc",
        "......######"),
    CAT("Glückskatze",
        "..##........",
        "..#o#.......",
        "..#co#......",
        "..#cpo######",
        "..#cppcooooo",
        "..#cccoooocc",
        "..#cccccoocc",
        "..#ccccccccc",
        "..#ccc##cccc",
        "..#cccW#cccc",
        "##cccc##cccr",
        "..#crrcccccr",
        ".##ccccccc#c",
        "...#cccccccc",
        "....########",
        ".....#rrrr#y",
        "......####yy",
        "..........##"),
    PENGUIN("Pinguin",
        ".......#####",
        ".....##nnnnn",
        "....#nnnnnnn",
        "...#nnnnnnnn",
        "...#nnnWWWnn",
        "..#nnWWWWWWn",
        "..#nnWWWWWWW",
        "..#nWW##WWWW",
        "..#nWWW#WWWW",
        "..#nWW##WWyy",
        "..#nWrrWWyyy",
        ".#nnWWWWWWoo",
        ".#nnWWWWWWWW",
        ".#nnWWWWWWWW",
        "..#nnWWWWWWW",
        "...#nnWWWWWW",
        "....########",
        "....#yyy#...",
        ".....###....");

    final String label;
    private final Bitmap image;

    Mascot(String label, String... rows) {
        this.label = label;
        image = Bitmap.createBitmap(24, 24, Bitmap.Config.ARGB_8888);
        String keys = "#abohcprWyn";
        int[] colors = {0xff39262a, 0xff956138, 0xffbf7949, 0xffdb6124, 0xffffb647,
            0xffffefcc, 0xfff49a91, 0xffdf6860, 0xffffffff, 0xffffbc30, 0xff24435a};
        for (int row = 0; row < rows.length; row++) {
            int y = row + (24 - rows.length) / 2;
            for (int x = 0; x < 12; x++) {
                int index = keys.indexOf(rows[row].charAt(x));
                if (index < 0) continue;
                image.setPixel(x, y, colors[index]);
                image.setPixel(23 - x, y, colors[index]);
            }
        }
    }

    static void show(TextView view, String host, int size) {
        String prefix = host.split("-", 2)[0].toUpperCase(Locale.ROOT);
        for (Mascot animal : values()) {
            if (!animal.name().equals(prefix)) continue;
            BitmapDrawable icon = new BitmapDrawable(view.getResources(), animal.image);
            icon.setFilterBitmap(false);
            int pixels = 24 * Math.max(1, Math.round(size / 24f));
            icon.setBounds(0, 0, pixels, pixels);
            view.setCompoundDrawablesRelative(icon, null, null, null);
            view.setCompoundDrawablePadding(size / 4);
            view.setText(animal.label + "\n" + host);
            return;
        }
        view.setCompoundDrawablesRelative(null, null, null, null);
        view.setText(host);
    }
}
