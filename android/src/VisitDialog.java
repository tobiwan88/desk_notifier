package de.desknotifier;

import android.app.*;
import android.content.res.ColorStateList;
import android.text.InputFilter;
import android.os.Handler;
import android.os.Looper;
import android.view.*;
import android.widget.*;
import org.json.*;
import java.util.ArrayList;
import java.util.function.Consumer;

// Bit positions match the persisted Bond inventory and action order in the firmware.
final class VisitDialog extends Dialog {
    private static final String[] ACTION = {"feed","coffee","party","pet","play","water","goodnight","gift"};
    private static final String[] FOOD = {"acorn","hazelnut","berry"};
    private static final String[] GIFT = {"flower","pebble","feather","shell","pinecone","heart"};
    private static final String[] GIFTS = {"🌸 Blume","🪨 Kiesel","🪶 Feder","🐚 Muschel","🌲 Zapfen","❤️ Herz"};
    private static final String[] LEVEL = {"Schüchtern","Vertraut","Freunde","Beste Freunde","Familie"};
    private static final String[] IDS = {"tophat","flowercrown","beret","pirate","cowboy","chef","viking","acorncrown","pumpkin","bunnyears","tracht",
        "glasses","jumper","swimring","alps","beach","forest","blossom","skyline","fairylights","curtains","photo","poster","aquarium","lavalamp",
        "record","cactus","hamster","hedgehog","nest","owl"};
    private static final String[] ITEMS = {"🎩 Zylinder","🌼 Blumenkranz","🎨 Baskenmütze","🏴‍☠️ Piratenhut","🤠 Cowboyhut","👨‍🍳 Kochmütze","⚔️ Wikingerhelm",
        "👑 Eichelkrone","🎃 Kürbishut","🐰 Hasenohren","🥨 Trachtenhut","🥳 Partybrille","🎄 Weihnachtspulli","🛟 Schwimmring","🏔️ Almwiese","🏖️ Strand",
        "🍂 Herbstwald","🌸 Kirschblüte","🌃 Stadtlichter","✨ Lichterkette","🪟 Vorhänge","🖼️ Foto","🗻 Poster","🐠 Aquarium","🪔 Lavalampe","🎶 Plattenspieler",
        "🌵 Kaktus","🐹 Hamster","🦔 Igel","🐣 Nest","🦉 Eule"};

    private final MainActivity ui;
    private final Consumer<String> send;
    private final TextView avatar, stats, reply, shelf, wardrobe;
    private final LinearLayout shop;
    private final ProgressBar progress;
    private final ArrayList<Button> buttons = new ArrayList<>();
    private final String species;
    // Per animal (Mascot): action labels, reply texts and treat names; the wire ids in FOOD never change.
    private final String[] label, replyText;
    private String[] treat;
    private final Button[] actions = new Button[8];
    private final boolean fixedTreats;
    private String name = "", pending;
    private AlertDialog popup;
    private final Handler timer = new Handler(Looper.getMainLooper());
    private final Runnable refresh = () -> request("get");

    VisitDialog(MainActivity activity, String host, boolean ble, Consumer<String> sender) {
        super(activity, android.R.style.Theme_Material_Light_NoActionBar);
        ui = activity;
        send = sender;
        Mascot animal = Mascot.of(host);
        Mascot look = animal != null ? animal : Mascot.SQUIRREL;
        label = look.actions();
        replyText = look.replies();
        treat = look.treats();
        fixedTreats = animal != null;
        LinearLayout root = new LinearLayout(ui);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(MainActivity.CANVAS);
        getWindow().getDecorView().setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR | View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR);
        root.setOnApplyWindowInsetsListener((view, insets) -> {
            view.setPadding(ui.dp(18) + insets.getSystemWindowInsetLeft(), ui.dp(8) + insets.getSystemWindowInsetTop(),
                ui.dp(18) + insets.getSystemWindowInsetRight(), ui.dp(8) + insets.getSystemWindowInsetBottom());
            return insets;
        });
        setContentView(root);
        LinearLayout top = row(root);
        avatar = ui.label(top, "", 20);
        Mascot.show(avatar, host, ui.dp(52));
        species = avatar.getText().toString().split("\n")[0];
        avatar.setText(species);
        avatar.setGravity(Gravity.CENTER_VERTICAL);
        avatar.setLayoutParams(new LinearLayout.LayoutParams(0, -2, 1));
        Button close = ui.button(top, "← Übersicht", false, ui::showOverview);
        close.setLayoutParams(new LinearLayout.LayoutParams(ui.dp(125), -2));
        ScrollView scroll = new ScrollView(ui);
        root.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1));
        LinearLayout body = new LinearLayout(ui);
        body.setOrientation(LinearLayout.VERTICAL);
        scroll.addView(body);
        LinearLayout card = ui.box(body, true);
        stats = ui.label(card, "", 16);
        progress = new ProgressBar(ui, null, android.R.attr.progressBarStyleHorizontal);
        progress.setMax(20);
        progress.setProgressTintList(ColorStateList.valueOf(MainActivity.EMERALD));
        ui.add(card, progress, 6);
        reply = ui.label(card, "", 16);
        reply.setTypeface(ui.medium);
        reply.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);
        LinearLayout pair = null;
        for (int i = 0; i < ACTION.length; i++) {
            final int index = i;
            if (i % 2 == 0) pair = row(body);
            actions[i] = actionButton(pair, label[i], () -> choose(index));
            LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(0, -2, 1);
            params.setMargins(i % 2 == 0 ? 0 : ui.dp(4), ui.dp(8), i % 2 == 0 ? ui.dp(4) : 0, 0);
            actions[i].setLayoutParams(params);
        }
        actionButton(body, "Namen ändern", this::rename);
        LinearLayout gifts = ui.box(body, true);
        ui.label(gifts, "Geschenkregal", 20);
        shelf = ui.label(gifts, "", 16);
        shop = ui.box(body, true);
        LinearLayout closet = ui.box(body, true);
        ui.label(closet, "Garderobe", 20);
        wardrobe = ui.label(closet, "", 16);
        actionButton(body, "Aktualisieren · " + (ble ? "Bluetooth" : "WLAN"), () -> request("get"));
        ui.button(body, "Zurück zum Gerät", false, this::dismiss);
        body.setPadding(0, 0, 0, ui.dp(20));
    }

    private LinearLayout row(LinearLayout parent) {
        LinearLayout layout = new LinearLayout(ui);
        layout.setGravity(Gravity.CENTER_VERTICAL);
        return ui.add(parent, layout, 0);
    }

    private Button actionButton(LinearLayout parent, String title, Runnable click) {
        Button b = ui.button(parent, title, false, click);
        buttons.add(b);
        return b;
    }

    @Override public void onWindowFocusChanged(boolean focused) {
        super.onWindowFocusChanged(focused);
        timer.removeCallbacks(refresh);
        if (focused && pending == null) timer.postDelayed(refresh, 30000);
    }

    @Override public void dismiss() {
        timer.removeCallbacks(refresh);
        if (popup != null) popup.dismiss();
        super.dismiss();
    }

    private void choose(int i) {
        if (i != 0 && i != 7) { request(ACTION[i]); return; }
        popup = new AlertDialog.Builder(ui).setTitle(label[i]).setItems(i == 0 ? treat : GIFTS,
            (d, j) -> request(ACTION[i] + ":" + (i == 0 ? FOOD : GIFT)[j])).setNegativeButton("Zurück", null).show();
    }

    private void rename() {
        EditText edit = new EditText(ui);
        edit.setSingleLine();
        edit.setFilters(new InputFilter[]{new InputFilter.LengthFilter(11)});
        edit.setText(name);
        edit.setHint("Name");
        popup = new AlertDialog.Builder(ui).setTitle("Wie soll ich heißen?")
            .setMessage("Bis zu 11 Zeichen (A–Z, 0–9, Leerzeichen und Bindestrich). Leer lassen zum Zurücksetzen.")
            .setView(edit).setNegativeButton("Abbrechen", null).setPositiveButton("Speichern", null).show();
        popup.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(v -> {
            String value = edit.getText().toString().trim();
            if (!value.matches("[a-zA-Z0-9 -]{0,11}")) { edit.setError("Bitte nur die erlaubten Zeichen verwenden"); return; }
            popup.dismiss();
            request("name:" + value);
        });
    }

    void request(String command) {
        if (pending != null) return;
        timer.removeCallbacks(refresh);
        pending = command;
        for (Button b : buttons) b.setEnabled(false);
        reply.setText("Einen Moment …");
        send.accept("V1:" + command);
    }

    private String reaction(JSONObject s) {
        String msg = answer(s);
        // The visit counted, but the animal only shows up once the alarm is acknowledged.
        if (s.optInt("later") == 1 || s.optBoolean("later")) msg += "\nErst lüften, dann bin ich da.";
        return msg;
    }

    private String answer(JSONObject s) {
        String result = s.optString("result");
        switch (result) {
            case "bought": return "Gekauft! Schau beim Auspacken zu.";
            case "owned": return "Das habe ich schon.";
            case "not_today": return "Heute nicht mehr im Angebot.";
            case "coins": return "Dafür fehlen noch Münzen.";
            case "closed": return "Der Shop öffnet mit fünf Herzen.";
            case "clock": return "Die Uhr synchronisiert sich noch. Bitte gleich erneut versuchen.";
        }
        if (s.optInt("time") == 0) return "Ich warte noch auf die Uhrzeit. Prüfe das WLAN und tippe auf Aktualisieren.";
        if (pending.startsWith("name:")) return "Name gespeichert.";
        if (s.optInt("full") == 1) return "Ich bin schon satt. Danke!";
        String msg = "Schau beim Besuch auf das Display!";
        for (int i = 0; i < ACTION.length; i++)
            if (pending.split(":")[0].equals(ACTION[i])) msg = replyText[i];
        if (pending.startsWith("goodnight") && hourNow() >= 5 && hourNow() < 18) msg = "Zeit für ein Nickerchen!";
        if (s.optInt("new") == 1) msg = "Neu im Geschenkregal!";
        if (s.optInt("up") == 1) msg = "Ein Herz mehr! " + msg;
        else if (s.optInt("back") == 1) msg = "Willkommen zurück! " + msg;
        if (s.optInt("gain") > 0) msg += "  +" + s.optInt("gain") + " Punkte";
        if (s.optInt("earned") > 0) msg += "  +" + s.optInt("earned") + " 🪙";
        return msg;
    }

    private static int hourNow() {
        return java.util.Calendar.getInstance().get(java.util.Calendar.HOUR_OF_DAY);
    }

    void receive(JSONObject s) {
        if (!isShowing()) return;
        try {
            if (s == null) throw new JSONException("offline");
            int level = s.getInt("level"), coins = s.getInt("coins");
            if (level < 0 || level >= LEVEL.length) throw new JSONException("bad level");
            name = s.getString("name");
            JSONArray names = s.optJSONArray("treats");
            if (!fixedTreats && names != null && names.length() == 3)  // unknown animal: take the firmware's labels
                treat = new String[]{names.optString(0), names.optString(1), names.optString(2)};
            avatar.setText(name.isEmpty() ? species : name + "\n" + species);
            String hearts = "";
            for (int i = 0; i < 5; i++) hearts += i <= level ? "❤️" : "🤍";
            stats.setText(hearts + "   " + LEVEL[level] + "   🪙 " + coins + "\n" +
                s.getInt("visits") + " Besuche · Serie " + s.getInt("streak") + " · Rekord " + s.getInt("best"));
            progress.setProgress(level == 4 ? 20 : Math.max(0, s.getInt("score") - level * 20));
            reply.setText(reaction(s));
            for (int i = 0; i < actions.length; i++)
                actions[i].setText(label[i] + ((s.getInt("done") & (1 << i)) != 0 ? " ✓" : ""));
            ArrayList<String> collected = new ArrayList<>();
            for (int i = 0; i < GIFTS.length; i++) if ((s.getInt("gifts") & (1 << i)) != 0) collected.add(GIFTS[i]);
            shelf.setText(collected.isEmpty() ? "Hier ist Platz für deine Geschenke." : String.join("   ", collected));
            buttons.removeIf(b -> b.getParent() == shop);
            shop.removeAllViews();
            ui.label(shop, "Shop · " + coins + " 🪙", 20);
            JSONArray offers = s.getJSONArray("offer");
            if (level < 4) ui.label(shop, "Der Shop öffnet mit fünf Herzen.", 16);
            else if (offers.length() == 0) ui.label(shop, "Heute gibt es nichts Neues.", 16);
            else for (int j = 0; j < offers.length(); j++) {
                JSONArray offer = offers.getJSONArray(j);
                int i = offer.getInt(0), price = offer.getInt(1);
                if (i < 0 || i >= IDS.length) continue;
                String label = ITEMS[i] + " · " + price + " 🪙" + (offer.getInt(2) == 1 ? " 🍂" : "");
                Button buy = ui.button(shop, label + (coins < price ? " (noch " + (price - coins) + ")" : ""), false,
                    () -> popup = new AlertDialog.Builder(ui).setTitle(label).setMessage("Für " + price + " Münzen kaufen?")
                        .setNegativeButton("Abbrechen", null).setPositiveButton("Kaufen", (d, k) -> request("buy:" + IDS[i])).show());
                if (coins >= price) buttons.add(buy); else buy.setEnabled(false);
            }
            ArrayList<String> owned = new ArrayList<>();
            for (int i = 0; i < ITEMS.length; i++) if ((s.getLong("owned") & (1L << i)) != 0)
                owned.add(ITEMS[i] + ((s.getLong("wear") & (1L << i)) != 0 ? " ✓" : ""));
            wardrobe.setText(owned.isEmpty() ? "Hier erscheinen deine Einkäufe." : String.join("   ", owned) + "\n✓ Heute in Gebrauch");
        } catch (JSONException e) {
            reply.setText("Keine Bestätigung. Bitte zuerst aktualisieren.");
        } finally {
            pending = null;
            for (Button b : buttons) b.setEnabled(true);
            if (isShowing() && getWindow().getDecorView().hasWindowFocus()) timer.postDelayed(refresh, 30000);
        }
    }
}
