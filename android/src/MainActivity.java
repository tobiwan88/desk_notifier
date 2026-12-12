package de.desknotifier;

import android.Manifest;
import android.app.*;
import android.bluetooth.*;
import android.bluetooth.le.*;
import android.content.*;
import android.content.pm.PackageManager;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.*;
import android.text.InputType;
import android.util.Patterns;
import android.view.*;
import android.widget.*;
import org.json.*;
import java.io.*;
import java.net.*;
import java.util.*;
import static java.nio.charset.StandardCharsets.UTF_8;

public final class MainActivity extends Activity {
    static final int CANVAS = 0xfff7f6f2, INK = 0xff22182c, MUTED = 0xff635871,
        SIGNAL = 0xffffb703, COBALT = 0xff0077e6, EMERALD = 0xff00a859;
    Typeface display, body, medium, mono;
    private ScrollView scroll;
    private Button overview;
    private Runnable removeBackHandler;
    private final Handler handler = new Handler(Looper.getMainLooper());
    private BluetoothLeScanner scanner;
    private ScanCallback search;
    private DeskLink link;
    private LinearLayout root, devices, detail, controls, form;
    private TextView message, wifi, feedback, connectedDevice;
    private VisitDialog visitDialog;
    private String host;
    private Button visit, find, disconnect, refresh, scan, save, next, ackButton, browser;
    private CheckBox viaBle;
    private TextView transport;
    private boolean supportsControl, online;
    private EditText name, password;
    private String target, ip;
    private CharSequence lastStatus;
    private long deadline;

    int dp(int n) { return Math.round(n * getResources().getDisplayMetrics().density); }

    private GradientDrawable shape(int color, int radius) {
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(color);
        bg.setCornerRadius(dp(radius));
        return bg;
    }

    <T extends View> T add(LinearLayout parent, T view, int gap) {
        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(-1, -2);
        params.topMargin = dp(gap);
        parent.addView(view, params);
        return view;
    }

    LinearLayout box(LinearLayout parent, boolean card) {
        LinearLayout layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);
        if (card) {
            GradientDrawable surface = shape(Color.WHITE, 16);
            surface.setStroke(dp(1), 0xffe6e1ea);
            layout.setBackground(surface);
            layout.setPadding(dp(18), dp(10), dp(18), dp(18));
        }
        return add(parent, layout, card ? 16 : 0);
    }

    TextView label(LinearLayout parent, String text, int size) {
        TextView v = new TextView(this);
        v.setText(text);
        v.setTextSize(size);
        v.setTextColor(size >= 20 ? INK : MUTED);
        v.setTypeface(size >= 20 ? display : body);
        return add(parent, v, 8);
    }

    Button button(LinearLayout parent, String text, boolean primary, Runnable click) {
        Button b = new Button(this);
        b.setAllCaps(false);
        b.setText(text);
        b.setTextSize(16);
        b.setTypeface(medium);
        b.setTextColor(INK);
        b.setElevation(0);
        b.setStateListAnimator(null);
        GradientDrawable surface = shape(primary ? SIGNAL : Color.WHITE, 12);
        if (!primary) surface.setStroke(dp(1), 0xffddd8e4);
        b.setBackground(new android.graphics.drawable.RippleDrawable(
            android.content.res.ColorStateList.valueOf(0x33000000),
            surface, null));
        b.setOnClickListener(v -> click.run());
        b.setMinHeight(dp(52));
        return add(parent, b, 10);
    }

    private EditText field(String hint, int type) {
        EditText e = new EditText(this);
        e.setTypeface(body);
        e.setSingleLine();
        e.setHint(hint);
        e.setTextColor(INK);
        e.setHintTextColor(MUTED);
        e.setInputType(InputType.TYPE_CLASS_TEXT | type);
        e.setSaveEnabled(false);
        e.setImportantForAutofill(View.IMPORTANT_FOR_AUTOFILL_NO);
        return add(form, e, 10);
    }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        display = Typeface.createFromAsset(getAssets(), "fonts/sora-700.ttf");
        body = Typeface.createFromAsset(getAssets(), "fonts/inter-400.ttf");
        medium = Typeface.createFromAsset(getAssets(), "fonts/inter-600.ttf");
        mono = Typeface.createFromAsset(getAssets(), "fonts/fira-code-450.ttf");

        LinearLayout page = new LinearLayout(this);
        page.setOrientation(LinearLayout.VERTICAL);
        page.setBackgroundColor(CANVAS);
        page.setOnApplyWindowInsetsListener((v, insets) -> {
            v.setPadding(insets.getSystemWindowInsetLeft(), insets.getSystemWindowInsetTop(),
                insets.getSystemWindowInsetRight(), insets.getSystemWindowInsetBottom());
            return insets;
        });
        overview = button(page, "←  Zurück zur Übersicht", false, this::showOverview);
        overview.setGravity(Gravity.START | Gravity.CENTER_VERTICAL);
        overview.setPadding(dp(22), 0, dp(22), 0);
        overview.setBackgroundColor(CANVAS);
        overview.setTextColor(0xff005db6);
        scroll = new ScrollView(this);
        page.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1));
        setContentView(page);
        root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(dp(22), dp(20), dp(22), dp(28));
        scroll.addView(root);
        TextView title = label(root, "Desk Notifier", 29);
        android.graphics.drawable.Drawable icon = getDrawable(getApplicationInfo().icon);
        icon.setBounds(0, 0, dp(52), dp(52));
        title.setCompoundDrawablesRelative(icon, null, null, null);
        title.setCompoundDrawablePadding(dp(12));
        title.setGravity(Gravity.CENTER_VERTICAL);
        View signal = add(root, new View(this), 12);
        signal.getLayoutParams().height = dp(3);
        signal.setBackground(new GradientDrawable(GradientDrawable.Orientation.LEFT_RIGHT,
            new int[]{SIGNAL, 0xffff5d8f, 0xff00a6fb}));
        message = label(root, "", 16);
        find = button(root, "Geräte suchen", true, this::findDevices);
        devices = box(root, false);
        detail = box(root, false);
        LinearLayout info = box(detail, true);
        connectedDevice = label(info, "", 18);
        connectedDevice.setGravity(Gravity.CENTER_VERTICAL);
        connectedDevice.setTypeface(display);
        visit = button(info, "Besuchen", true, this::openVisit);
        wifi = label(info, "", 17);
        refresh = button(info, "Status aktualisieren", false, () -> link.refresh());
        controls = box(detail, true);
        label(controls, "Anzeige steuern", 21);
        viaBle = add(controls, new CheckBox(this), 4);
        viaBle.setText("Über Bluetooth steuern");
        viaBle.setTypeface(medium);
        viaBle.setTextSize(16);
        viaBle.setTextColor(INK);
        viaBle.setOnCheckedChangeListener((button, checked) -> {
            feedback.setText("");
            updateTransport();
        });
        transport = label(controls, "", 15);
        next = button(controls, "Nächste Seite", true, () -> command(false));
        ackButton = button(controls, "Lüftungserinnerung pausieren", false, () -> command(true));
        browser = button(controls, "Gerät im Browser öffnen", false, () -> {
            try { startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse("http://" + ip + "/"))); }
            catch (ActivityNotFoundException ex) { feedback.setText("Kein Browser installiert."); }
        });
        feedback = label(controls, "", 15);
        form = box(detail, true);
        label(form, "WLAN einrichten", 21);
        label(form, "Wähle ein 2,4-GHz-Netz oder gib den Namen ein.", 15);
        scan = button(form, "WLANs suchen", false, () -> {
            lastStatus = wifi.getText();
            wifi.setText("Das Gerät sucht WLANs …");
            link.networks();
        });
        name = field("WLAN-Name", InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);
        password = field("WLAN-Passwort", InputType.TYPE_TEXT_VARIATION_PASSWORD);
        save = button(form, "Mit WLAN verbinden", true, this::submit);
        disconnect = button(root, "Verbindung trennen", false, () -> reset("Verbindung getrennt."));
        reset("Schalte dein Gerät ein und halte das Handy in die Nähe.");
    }

    private void stopSearch() {
        handler.removeCallbacksAndMessages(null);
        if (search != null && scanner != null) {
            try { scanner.stopScan(search); } catch (IllegalStateException | SecurityException ignored) {}
        }
        search = null;
        find.setEnabled(true);
    }

    void showOverview() {
        ((android.view.inputmethod.InputMethodManager) getSystemService(INPUT_METHOD_SERVICE))
            .hideSoftInputFromWindow(root.getWindowToken(), 0);
        reset("Wähle dein Gerät aus.");
    }

    private void enterDevice() {
        stopSearch();
        devices.setVisibility(View.GONE);
        find.setVisibility(View.GONE);
        disconnect.setVisibility(View.VISIBLE);
        overview.setVisibility(View.VISIBLE);
        scroll.scrollTo(0, 0);
        if (Build.VERSION.SDK_INT >= 33) {
            android.window.OnBackInvokedCallback back = this::showOverview;
            getOnBackInvokedDispatcher().registerOnBackInvokedCallback(
                android.window.OnBackInvokedDispatcher.PRIORITY_DEFAULT, back);
            removeBackHandler = () -> getOnBackInvokedDispatcher().unregisterOnBackInvokedCallback(back);
        }
    }

    @Override public void onBackPressed() {
        if (link != null) showOverview();
        else super.onBackPressed();
    }

    void reset(String text) {
        stopSearch();
        if (link != null) link.close();
        link = null;
        if (visitDialog != null) visitDialog.dismiss();
        visitDialog = null;
        target = ip = null;
        supportsControl = online = false;
        viaBle.setChecked(false);
        name.setText("");
        password.setText("");
        feedback.setText("");
        if (removeBackHandler != null) removeBackHandler.run();
        removeBackHandler = null;
        devices.setVisibility(View.VISIBLE);
        overview.setVisibility(View.GONE);
        scroll.scrollTo(0, 0);
        message.setTextColor(MUTED);
        detail.setVisibility(View.GONE);
        disconnect.setVisibility(View.GONE);
        find.setVisibility(View.VISIBLE);
        message.setText(text);
    }

    @Override protected void onDestroy() {
        reset("");
        super.onDestroy();
    }

    @Override protected void onStop() {
        super.onStop();
        if (search != null) {
            stopSearch();
            message.setText("Suche beendet.");
        }
    }

    private void findDevices() {
        String[] permissions = Build.VERSION.SDK_INT >= 31 ?
            new String[]{Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT} :
            new String[]{Manifest.permission.ACCESS_FINE_LOCATION};
        for (String p : permissions) {
            if (checkSelfPermission(p) != PackageManager.PERMISSION_GRANTED) {
                requestPermissions(permissions, 1);
                return;
            }
        }
        BluetoothAdapter adapter = getSystemService(BluetoothManager.class).getAdapter();
        if (adapter == null) { message.setText("Bluetooth LE ist nicht verfügbar."); return; }
        scanner = adapter.getBluetoothLeScanner();
        if (scanner == null) { message.setText("Bitte Bluetooth einschalten und erneut suchen."); return; }
        devices.removeAllViews();
        find.setEnabled(false);
        message.setText("Suche nach Desk Notifier …");
        search = new ScanCallback() {
            final Set<String> seen = new HashSet<>();
            @Override public void onScanResult(int type, ScanResult result) {
                if (search != this) return;
                BluetoothDevice device = result.getDevice();
                if (!seen.add(device.getAddress())) return;
                String title = result.getScanRecord() == null ? null : result.getScanRecord().getDeviceName();
                if (title == null) title = device.getName();
                if (title == null) title = "Desk " + device.getAddress().substring(9);
                message.setText("Wähle dein Gerät aus.");
                Button deviceButton = button(devices, title, false, () -> {
                    enterDevice();
                    message.setText("Beim ersten Verbinden oben nach unten wischen und „Kopplungsanfrage“ öffnen. Gib dort die sechs Ziffern vom Gerät ein.");
                    link = new DeskLink(MainActivity.this, device);
                });
                deviceButton.setGravity(Gravity.START | Gravity.CENTER_VERTICAL);
                deviceButton.setPadding(dp(14), dp(8), dp(14), dp(8));
                Mascot.show(deviceButton, title, dp(54));
                styleDevice(deviceButton);
                deviceButton.setTextSize(17);
            }
            @Override public void onScanFailed(int code) {
                if (search == this) reset("Suche fehlgeschlagen. Bitte kurz warten und erneut versuchen.");
            }
        };
        scanner.startScan(Collections.singletonList(new ScanFilter.Builder()
            .setServiceUuid(new ParcelUuid(DeskLink.SERVICE)).build()),
            new ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build(), search);
        handler.postDelayed(() -> {
            stopSearch();
            if (devices.getChildCount() == 0) message.setText("Kein Gerät gefunden. Prüfe, ob es schon mit einem anderen Handy verbunden ist."
                + (Build.VERSION.SDK_INT < 31 ? " Bitte auch den Standort einschalten." : ""));
        }, 12000);
    }

    @Override public void onRequestPermissionsResult(int code, String[] permissions, int[] grants) {
        super.onRequestPermissionsResult(code, permissions, grants);
        if (grants.length > 0 && Arrays.stream(grants).allMatch(g -> g == PackageManager.PERMISSION_GRANTED))
            findDevices();
        else message.setText("Bitte die Berechtigung für die Bluetooth-Suche in den App-Einstellungen erlauben.");
    }

    void busy(boolean busy) {
        for (Button b : new Button[]{scan, refresh, save, next, ackButton, visit}) {
            b.setEnabled(!busy);
            b.setAlpha(busy ? .45f : 1f);
        }
    }

    void networks(JSONArray list) throws JSONException {
        wifi.setText(lastStatus);
        if (list.length() == 0) { failure("Kein WLAN gefunden. Gib den Namen direkt ein."); return; }
        String[] names = new String[list.length()];
        String[] labels = new String[list.length()];
        for (int i = 0; i < names.length; i++) {
            JSONObject n = list.getJSONObject(i);
            names[i] = n.getString("ssid");
            labels[i] = names[i] + (n.optBoolean("sec") ? "" : " (offen)");
        }
        new AlertDialog.Builder(this).setTitle("WLAN auswählen").setItems(labels, (dialog, i) -> {
            name.setText(names[i]);
            password.setText("");
            password.requestFocus();
        }).setNegativeButton("Abbrechen", null).show();
    }

    private void submit() {
        String ssid = name.getText().toString(), pass = password.getText().toString();
        int size = pass.getBytes(UTF_8).length;
        if (ssid.isEmpty() || ssid.getBytes(UTF_8).length > 32) {
            name.setError("WLAN-Name mit 1 bis 32 Bytes eingeben");
        } else if (size == 0) {
            DeskLink current = link;
            new AlertDialog.Builder(this).setMessage("Ist „" + ssid + "“ ein offenes WLAN ohne Passwort?")
                .setPositiveButton("Ja, verbinden", (d, i) -> { if (current == link) send(ssid, pass); })
                .setNegativeButton("Abbrechen", null).show();
        } else if (size < 8 || size > 63) {
            password.setError("Passwort mit 8 bis 63 Bytes eingeben");
        } else send(ssid, pass);
    }

    private void send(String ssid, String pass) {
        ((android.view.inputmethod.InputMethodManager) getSystemService(INPUT_METHOD_SERVICE))
            .hideSoftInputFromWindow(password.getWindowToken(), 0);
        target = ssid;
        online = false;
        updateTransport();
        wifi.setText("WLAN-Daten werden übertragen …");
        link.save(ssid, pass);
    }

    void saved() {
        password.setText("");
        deadline = SystemClock.elapsedRealtime() + 30000;
        wifi.setText("Verbinde mit „" + target + "“ …");
        wifi.requestRectangleOnScreen(new Rect(0, 0, wifi.getWidth(), wifi.getHeight()));
    }

    void failure(String text) {
        target = null;
        wifi.setText(text);
        Toast.makeText(this, text, Toast.LENGTH_LONG).show();
    }

    private void styleDevice(TextView view) {
        String text = view.getText().toString();
        int split = text.indexOf('\n');
        if (split < 0) return;
        android.text.SpannableString styled = new android.text.SpannableString(text);
        int flags = android.text.Spanned.SPAN_EXCLUSIVE_EXCLUSIVE;
        if (Build.VERSION.SDK_INT >= 28)
            styled.setSpan(new android.text.style.TypefaceSpan(mono), split + 1, text.length(), flags);
        styled.setSpan(new android.text.style.RelativeSizeSpan(.78f), split + 1, text.length(), flags);
        styled.setSpan(new android.text.style.ForegroundColorSpan(MUTED), split + 1, text.length(), flags);
        view.setText(styled);
    }

    boolean status(JSONObject data) throws JSONException {
        String ssid = data.getString("ssid");
        ip = data.getString("ip");
        online = "connected".equals(data.getString("wifi")) && Patterns.IP_ADDRESS.matcher(ip).matches();
        message.setTextColor(0xff00723d);
        message.setText("●  Bluetooth verbunden");
        host = data.getString("host");
        Mascot.show(connectedDevice, host, dp(54));
        styleDevice(connectedDevice);
        visit.setVisibility(data.optInt("visit") == 1 ? View.VISIBLE : View.GONE);
        visit.setText(connectedDevice.getText().toString().split("\n")[0] + " besuchen");
        detail.setVisibility(View.VISIBLE);
        if (target != null && !(online && target.equals(ssid))) {
            if (SystemClock.elapsedRealtime() < deadline) return true;
            failure("WLAN-Verbindung noch nicht bestätigt. Bitte Passwort und Empfang prüfen.");
            return false;
        }
        target = null;
        boolean supported = data.optBoolean("control");
        if (supportsControl != supported) {
            supportsControl = supported;
            viaBle.setChecked(supported);
        }
        updateTransport();
        wifi.setText(online ? "Verbunden mit „" + ssid + "“\n" + ip :
            ssid.isEmpty() ? "Noch kein WLAN eingerichtet." : "Suche nach „" + ssid + "“ …");
        return false;
    }

    private void updateTransport() {
        controls.setVisibility(online || supportsControl ? View.VISIBLE : View.GONE);
        browser.setVisibility(online ? View.VISIBLE : View.GONE);
        viaBle.setVisibility(supportsControl && online ? View.VISIBLE : View.GONE);
        transport.setText(useBluetooth() ? "Direkt per Bluetooth · kein WLAN nötig" :
            "Steuerung per WLAN · beide Geräte müssen im selben Netz sein.");
    }

    private boolean useBluetooth() {
        return supportsControl && (!online || viaBle.isChecked());
    }

    void controlResult(boolean ok) {
        feedback.setText(ok ? "Befehl per Bluetooth bestätigt." : "Bluetooth-Befehl fehlgeschlagen.");
    }

    private void openVisit() {
        boolean bluetooth = useBluetooth();
        visitDialog = new VisitDialog(this, host, bluetooth, command -> {
            if (bluetooth) link.visit(command);
            else visitOverWifi(command);
        });
        visitDialog.show();
        visitDialog.request("get");
    }

    void visitResult(JSONObject result) {
        if (visitDialog != null) visitDialog.receive(result);
    }

    private void visitOverWifi(String command) {
        VisitDialog current = visitDialog;
        String address = ip;
        new Thread(() -> {
            HttpURLConnection connection = null;
            JSONObject result = null;
            try {
                URL url = new URL("http://" + address + "/api/visit");
                connection = (HttpURLConnection) url.openConnection(Proxy.NO_PROXY);
                connection.setInstanceFollowRedirects(false);
                connection.setConnectTimeout(3500);
                connection.setReadTimeout(3500);
                connection.setRequestMethod("POST");
                connection.setRequestProperty("Content-Type", "text/plain");
                connection.setDoOutput(true);
                byte[] data = command.getBytes(UTF_8);
                connection.setFixedLengthStreamingMode(data.length);
                try (OutputStream out = connection.getOutputStream()) { out.write(data); }
                try (BufferedReader in = new BufferedReader(new InputStreamReader(connection.getInputStream(), UTF_8))) {
                    String line = in.readLine();
                    if (line != null) result = new JSONObject(line);
                }
            } catch (IOException | JSONException ignored) {
                // A failed purchase or visit must never be resubmitted automatically.
            } finally { if (connection != null) connection.disconnect(); }
            JSONObject reply = result;
            runOnUiThread(() -> { if (visitDialog == current) current.receive(reply); });
        }).start();
    }

    private void command(boolean ack) {
        if (useBluetooth()) {
            feedback.setText("Sende per Bluetooth …");
            link.control(ack);
            return;
        }
        String address = ip;
        DeskLink current = link;
        feedback.setText("Sende …");
        new Thread(() -> {
            HttpURLConnection connection = null;
            int code = 0;
            try {
                URL url = new URL("http://" + address + (ack ? "/api/ack" : "/api/page"));
                connection = (HttpURLConnection) url.openConnection(Proxy.NO_PROXY);
                connection.setInstanceFollowRedirects(false);
                connection.setConnectTimeout(3500);
                connection.setReadTimeout(3500);
                connection.setRequestMethod("POST");
                connection.setRequestProperty("Content-Type", "application/json");
                connection.setDoOutput(true);
                try (OutputStream out = connection.getOutputStream()) {
                    out.write((ack ? "{}" : "{\"page\":\"next\"}").getBytes(UTF_8));
                }
                code = connection.getResponseCode();
            } catch (IOException ignored) {
                // A guest network may isolate clients even when both devices have an IP.
            } finally { if (connection != null) connection.disconnect(); }
            String result = code >= 200 && code < 300 ? "Befehl angenommen." :
                code == 401 || code == 403 ? "Gerät erfordert ein Token. Bitte im Browser öffnen." :
                "Gerät nicht erreichbar. Bitte WLAN und Status prüfen.";
            runOnUiThread(() -> { if (link == current && address.equals(ip) && !useBluetooth()) feedback.setText(result); });
        }).start();
    }
}
