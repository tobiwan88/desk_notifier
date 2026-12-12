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

    // The animal of a host name like "bunny-1a2b3c", or null for an unknown prefix.
    static Mascot of(String host) {
        String prefix = host.split("-", 2)[0].toUpperCase(Locale.ROOT);
        for (Mascot animal : values()) if (animal.name().equals(prefix)) return animal;
        return null;
    }

    // Action buttons in firmware order: feed, coffee, party, pet, play, water, goodnight, gift.
    String[] actions() {
        switch (this) {
            case BUNNY: return new String[]{"🥕 Füttern","🥤 Möhrensaft","🎉 Feiern","🤗 Streicheln","🎾 Ball spielen","🌱 Möhren gießen","🌙 Gute Nacht","🎁 Schenken"};
            case STAG: return new String[]{"🍎 Füttern","☕ Kaffeepause","🎉 Feiern","🤗 Streicheln","⚽ Fußball","🪴 Topf gießen","🌙 Gute Nacht","🎁 Schenken"};
            case CAT: return new String[]{"🐟 Füttern","🍵 Teezeit","🎉 Feiern","🤗 Streicheln","🧶 Wollknäuel","🎋 Bambus gießen","🌙 Gute Nacht","🎁 Schenken"};
            case PENGUIN: return new String[]{"🐟 Füttern","☕ Kaffeepause","🎉 Feiern","🤗 Streicheln","❄️ Schneeball","🌷 Blumen gießen","🌙 Gute Nacht","🎁 Schenken"};
            default: return new String[]{"🌰 Füttern","☕ Kaffeepause","🎉 Feiern","🤗 Streicheln","🎾 Spielen","🪴 Gießen","🌙 Gute Nacht","🎁 Schenken"};
        }
    }

    // Display names of the three treats; the wire ids stay acorn, hazelnut, berry for every animal.
    String[] treats() {
        switch (this) {
            case BUNNY: return new String[]{"🥕 Möhre","🍀 Klee","🍓 Erdbeere"};
            case STAG: return new String[]{"🍎 Apfel","🌰 Kastanie","🍇 Brombeere"};
            case CAT: return new String[]{"🐟 Fisch","🥛 Milch","🦐 Garnele"};
            case PENGUIN: return new String[]{"🐟 Hering","🦐 Garnele","🍪 Keks"};
            default: return new String[]{"🌰 Eichel","🥜 Haselnuss","🍓 Beere"};
        }
    }

    // Replies in action order; index 6 (good night) is replaced by nap() during the day.
    String[] replies() {
        switch (this) {
            case BUNNY: return new String[]{"Mampf mampf, so knackig!","Möhrensaft mit Strohhalm!","Zeit für einen Freudensprung!","Genau zwischen den Ohren!","Fang den Ball!","Wachst schön, Möhren!","Schlaf gut, Ohren runter!","Danke für das Geschenk!"};
            case STAG: return new String[]{"Knack! Das schmeckt!","Ein Schluck auf dem Baumstumpf!","Pass auf das Geweih auf!","Hihi, das kitzelt an der Stirn!","Kopfball! Nochmal!","Frisches Wasser vom Geweih!","Schlaf gut, ich lege mich hin!","Danke für das Geschenk!"};
            case CAT: return new String[]{"Mmm, genau mein Geschmack!","Teezeit, kleiner Finger hoch!","Meine Pfote winkt doppelt so schnell!","Schnurr … genau da!","Erwischt! Nochmal!","Der Bambus sagt danke!","Schlaf gut, ich rolle mich ein!","Danke für das Geschenk!"};
            case PENGUIN: return new String[]{"Schluck! Das schmeckt!","Endlich warme Flossen!","Watschel-Party, flatter flatter!","Glückliche Füße!","Schneeball! Zurück zu dir!","Blumenpower, danke fürs Gießen!","Schlaf gut!","Danke für das Geschenk!"};
            default: return new String[]{"Das schmeckt!","Zeit für eine Pause!","Lass uns tanzen!","Das tut gut!","Fang den Ball!","Danke fürs Gießen!","Schlaf gut!","Danke für das Geschenk!"};
        }
    }

    static void show(TextView view, String host, int size) {
        Mascot animal = of(host);
        if (animal != null) {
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
