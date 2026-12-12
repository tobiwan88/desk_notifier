package de.desknotifier;

import android.bluetooth.*;
import android.os.Handler;
import android.os.Looper;
import org.json.*;
import java.util.UUID;
import static java.nio.charset.StandardCharsets.UTF_8;

// One GATT operation at a time. All state and UI updates run on the main thread.
@SuppressWarnings("deprecation")
final class DeskLink extends BluetoothGattCallback {
    static UUID uuid(int n) {
        return UUID.fromString("6e2b000" + n + "-3b7c-4f1e-9a52-5d0a6c1e7b30");
    }
    static final UUID SERVICE = uuid(1);
    private final MainActivity ui;
    private final Handler timer = new Handler(Looper.getMainLooper());
    private BluetoothGatt link;
    private BluetoothGattCharacteristic status, config, scan;
    private boolean subscribed, waiting, notified, controlling, visiting;

    DeskLink(MainActivity ui, BluetoothDevice device) {
        this.ui = ui;
        link = device.connectGatt(ui, false, this, BluetoothDevice.TRANSPORT_LE);
        timeout(75000);
    }

    void close() {
        timer.removeCallbacksAndMessages(null);
        BluetoothGatt old = link;
        link = null;
        if (old != null) old.close();
    }

    private void timeout(int ms) {
        timer.removeCallbacksAndMessages(null);
        timer.postDelayed(() -> ui.reset("Keine Antwort. Bitte erneut verbinden und den Code am Gerät prüfen."), ms);
    }

    private void check(boolean ok) {
        if (!ok) ui.reset("Bluetooth-Verbindung fehlgeschlagen. Bitte erneut versuchen.");
    }

    private void event(BluetoothGatt g, Runnable action) {
        ui.runOnUiThread(() -> {
            if (g == link) action.run();
        });
    }

    @Override public void onConnectionStateChange(BluetoothGatt g, int code, int state) {
        event(g, () -> {
            if (code != 0 || state == BluetoothProfile.STATE_DISCONNECTED) {
                ui.reset("Verbindung getrennt. Bitte Gerät und Kopplung prüfen.");
            } else if (state == BluetoothProfile.STATE_CONNECTED) {
                if (!g.requestMtu(247)) check(g.discoverServices());
            }
        });
    }

    @Override public void onMtuChanged(BluetoothGatt g, int mtu, int code) {
        event(g, () -> { if (status == null) check(g.discoverServices()); });
    }

    @Override public void onServicesDiscovered(BluetoothGatt g, int code) {
        event(g, () -> {
            BluetoothGattService service = g.getService(SERVICE);
            if (code != 0 || service == null) { check(false); return; }
            status = service.getCharacteristic(uuid(2));
            config = service.getCharacteristic(uuid(3));
            scan = service.getCharacteristic(uuid(4));
            if (status == null || config == null || scan == null) { check(false); return; }
            awaitPairing();
        });
    }

    // The notifier initiates pairing on connect. A protected read during the
    // Android PIN prompt otherwise starts the 30-second ATT timeout.
    private void awaitPairing() {
        if (link.getDevice().getBondState() == BluetoothDevice.BOND_BONDED) {
            refresh();
        } else {
            timer.postDelayed(this::awaitPairing, 400);
        }
    }

    void refresh() {
        ui.busy(true);
        timeout(12000);
        check(link.readCharacteristic(status));
    }

    void control(boolean ack) {
        controlling = true;
        write(config, (ack ? "{\"action\":\"ack\"}" : "{\"action\":\"next\"}").getBytes(UTF_8));
    }

    void save(String name, String password) {
        try {
            JSONObject data = new JSONObject().put("ssid", name).put("pass", password);
            write(config, data.toString().getBytes(UTF_8));
        } catch (JSONException impossible) { throw new AssertionError(impossible); }
    }

    private void write(BluetoothGattCharacteristic c, byte[] bytes) {
        ui.busy(true);
        timeout(12000);
        c.setValue(bytes);
        check(link.writeCharacteristic(c));
    }

    void visit(String command) {
        visiting = true;
        write(scan, command.getBytes(UTF_8));
    }

    void networks() {
        ui.busy(true);
        timeout(12000);
        if (!subscribed) {
            BluetoothGattDescriptor d = scan.getDescriptor(UUID.fromString("00002902-0000-1000-8000-00805f9b34fb"));
            if (d != null && link.setCharacteristicNotification(scan, true)) {
                d.setValue(BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE);
                if (link.writeDescriptor(d)) return;
            }
        }
        startScan();
    }

    @Override public void onDescriptorWrite(BluetoothGatt g, BluetoothGattDescriptor d, int code) {
        event(g, () -> { subscribed = code == 0; startScan(); });
    }

    private void startScan() {
        notified = false;
        write(scan, new byte[]{1});
    }

    private void readNetworks() {
        waiting = false;
        timeout(10000);
        check(link.readCharacteristic(scan));
    }

    @Override public void onCharacteristicChanged(BluetoothGatt g, BluetoothGattCharacteristic c) {
        event(g, () -> {
            if (c == scan) {
                notified = true;
                if (waiting) readNetworks();
            }
        });
    }

    @Override public void onCharacteristicWrite(BluetoothGatt g, BluetoothGattCharacteristic c, int code) {
        event(g, () -> {
            if (visiting) {
                if (code == 0 && g.readCharacteristic(scan)) return;
                visiting = false;
                timer.removeCallbacksAndMessages(null);
                ui.busy(false);
                ui.visitResult(null);
            } else if (controlling) {
                controlling = false;
                timer.removeCallbacksAndMessages(null);
                ui.busy(false);
                ui.controlResult(code == 0);
            } else if (code != 0) {
                timer.removeCallbacksAndMessages(null);
                ui.busy(false);
                ui.failure("Übertragung fehlgeschlagen. Bitte erneut versuchen.");
            } else if (c == scan) {
                waiting = true;
                if (notified) readNetworks();
                else timer.postDelayed(this::readNetworks, 6500);
            } else {
                timer.removeCallbacksAndMessages(null);
                ui.saved();
                timer.postDelayed(this::refresh, 1500);
            }
        });
    }

    @Override public void onCharacteristicRead(BluetoothGatt g, BluetoothGattCharacteristic c, int code) {
        handleRead(g, c, c.getValue(), code);
    }

    @Override public void onCharacteristicRead(BluetoothGatt g, BluetoothGattCharacteristic c, byte[] value, int code) {
        handleRead(g, c, value, code);
    }

    private void handleRead(BluetoothGatt g, BluetoothGattCharacteristic c, byte[] value, int code) {
        event(g, () -> {
            timer.removeCallbacksAndMessages(null);
            if (visiting) {
                visiting = false;
                ui.busy(false);
                JSONObject result = null;
                if (code == 0 && value != null) {
                    try { result = new JSONObject(new String(value, UTF_8)); }
                    catch (JSONException ignored) { /* offer manual refresh */ }
                }
                ui.visitResult(result);
                return;
            }
            if (code != 0 || value == null) { check(false); return; }
            ui.busy(false);
            try {
                String json = new String(value, UTF_8);
                if (c == scan) ui.networks(new JSONArray(json));
                else if (ui.status(new JSONObject(json))) {
                    ui.busy(true);
                    timer.postDelayed(this::refresh, 1500);
                }
            } catch (JSONException broken) {
                ui.reset("Antwort unvollständig. Bitte erneut verbinden.");
            }
        });
    }
}
