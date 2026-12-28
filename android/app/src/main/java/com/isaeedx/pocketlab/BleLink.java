package com.isaeedx.pocketlab;

import android.annotation.SuppressLint;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothGatt;
import android.bluetooth.BluetoothGattCallback;
import android.bluetooth.BluetoothGattCharacteristic;
import android.bluetooth.BluetoothGattDescriptor;
import android.bluetooth.BluetoothGattService;
import android.bluetooth.BluetoothManager;
import android.bluetooth.BluetoothProfile;
import android.bluetooth.le.BluetoothLeScanner;
import android.bluetooth.le.ScanCallback;
import android.bluetooth.le.ScanFilter;
import android.bluetooth.le.ScanResult;
import android.bluetooth.le.ScanSettings;
import android.content.Context;
import android.os.Handler;
import android.os.Looper;
import android.os.ParcelUuid;

import java.io.ByteArrayOutputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayDeque;
import java.util.Collections;
import java.util.UUID;

/**
 * Nordic-UART style link to a PocketLab S3. All methods run on the main thread;
 * permissions are checked by the activity before scan() is called.
 */
@SuppressLint("MissingPermission")
@SuppressWarnings("deprecation")   // the old GATT calls work on every supported version
final class BleLink {
    interface Listener { void onEvent(String type, Object... pairs); }

    private static final UUID SERVICE = UUID.fromString("6e400001-b5a3-f393-e0a9-e50e24dcca9e");
    private static final UUID RX = UUID.fromString("6e400002-b5a3-f393-e0a9-e50e24dcca9e");
    private static final UUID TX = UUID.fromString("6e400003-b5a3-f393-e0a9-e50e24dcca9e");
    private static final UUID NOTIFY_CONFIG = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb");

    private final Context context;
    private final Listener listener;
    private final Handler main = new Handler(Looper.getMainLooper());
    private final ArrayDeque<byte[]> queue = new ArrayDeque<>();
    private final ByteArrayOutputStream incoming = new ByteArrayOutputStream();

    private BluetoothLeScanner scanner;
    private BluetoothGatt gatt;
    private BluetoothGattCharacteristic rx;
    private boolean writing;

    BleLink(Context context, Listener listener) {
        this.context = context.getApplicationContext();
        this.listener = listener;
    }

    private BluetoothAdapter adapter() {
        BluetoothManager manager = (BluetoothManager) context.getSystemService(Context.BLUETOOTH_SERVICE);
        return manager == null ? null : manager.getAdapter();
    }

    private final ScanCallback scanCallback = new ScanCallback() {
        @Override
        public void onScanResult(int type, ScanResult result) {
            String name = result.getScanRecord() == null ? null : result.getScanRecord().getDeviceName();
            listener.onEvent("found", "address", result.getDevice().getAddress(),
                    "name", name == null ? "" : name, "rssi", result.getRssi());
        }

        @Override
        public void onScanFailed(int errorCode) {
            listener.onEvent("error", "code", "scan_failed");
        }
    };

    // Not a lambda: javac rejects a lambda in a field initializer that reads the final field
    // "listener", which is only assigned in the constructor.
    private final Runnable endScan = new Runnable() {
        @Override
        public void run() {
            stopScan();
            listener.onEvent("scanEnd");
        }
    };

    void scan() {
        BluetoothAdapter adapter = adapter();
        if (adapter == null || !adapter.isEnabled() || adapter.getBluetoothLeScanner() == null) {
            listener.onEvent("error", "code", "bt_off");
            return;
        }
        stopScan();
        scanner = adapter.getBluetoothLeScanner();
        ScanFilter filter = new ScanFilter.Builder().setServiceUuid(new ParcelUuid(SERVICE)).build();
        ScanSettings settings = new ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build();
        scanner.startScan(Collections.singletonList(filter), settings, scanCallback);
        main.postDelayed(endScan, 8000);
    }

    private void stopScan() {
        main.removeCallbacks(endScan);
        if (scanner != null) {
            try {
                scanner.stopScan(scanCallback);
            } catch (IllegalStateException ignored) {
                // Bluetooth was switched off meanwhile
            }
            scanner = null;
        }
    }

    void connect(String address) {
        close();
        BluetoothAdapter adapter = adapter();
        if (adapter == null || !adapter.isEnabled() || !BluetoothAdapter.checkBluetoothAddress(address)) {
            listener.onEvent("error", "code", "bt_off");
            return;
        }
        gatt = adapter.getRemoteDevice(address).connectGatt(context, false, callback, BluetoothDevice.TRANSPORT_LE);
    }

    void write(String text) {
        if (rx == null) return;
        byte[] bytes = text.getBytes(StandardCharsets.UTF_8);
        for (int at = 0; at < bytes.length; at += 20) {
            byte[] part = new byte[Math.min(20, bytes.length - at)];
            System.arraycopy(bytes, at, part, 0, part.length);
            queue.add(part);
        }
        writeNext();
    }

    private void writeNext() {
        if (writing || gatt == null || rx == null || queue.isEmpty()) return;
        rx.setValue(queue.poll());
        writing = gatt.writeCharacteristic(rx);
        if (!writing) fail("lost");
    }

    void close() {
        stopScan();
        queue.clear();
        incoming.reset();
        writing = false;
        rx = null;
        if (gatt != null) {
            gatt.disconnect();
            gatt.close();
            gatt = null;
        }
    }

    private void fail(String code) {
        close();
        listener.onEvent("error", "code", code);
    }

    private final BluetoothGattCallback callback = new BluetoothGattCallback() {
        private void onMain(BluetoothGatt source, Runnable action) {
            main.post(() -> {
                if (source == gatt) action.run();     // ignore callbacks from closed links
            });
        }

        @Override
        public void onConnectionStateChange(BluetoothGatt g, int status, int state) {
            onMain(g, () -> {
                if (state == BluetoothProfile.STATE_CONNECTED && status == BluetoothGatt.GATT_SUCCESS) {
                    if (!g.requestMtu(247)) g.discoverServices();
                } else if (state == BluetoothProfile.STATE_DISCONNECTED) {
                    close();
                    listener.onEvent("lost");
                }
            });
        }

        @Override
        public void onMtuChanged(BluetoothGatt g, int mtu, int status) {
            onMain(g, g::discoverServices);
        }

        @Override
        public void onServicesDiscovered(BluetoothGatt g, int status) {
            onMain(g, () -> {
                BluetoothGattService service = g.getService(SERVICE);
                if (service == null) { fail("unsupported"); return; }
                BluetoothGattCharacteristic tx = service.getCharacteristic(TX);
                BluetoothGattDescriptor config = tx == null ? null : tx.getDescriptor(NOTIFY_CONFIG);
                if (config == null || service.getCharacteristic(RX) == null) { fail("unsupported"); return; }
                rx = service.getCharacteristic(RX);
                g.setCharacteristicNotification(tx, true);
                config.setValue(BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE);
                if (!g.writeDescriptor(config)) fail("failed");
            });
        }

        @Override
        public void onDescriptorWrite(BluetoothGatt g, BluetoothGattDescriptor d, int status) {
            onMain(g, () -> {
                if (status == BluetoothGatt.GATT_SUCCESS) listener.onEvent("connected");
                else fail("failed");
            });
        }

        @Override
        public void onCharacteristicWrite(BluetoothGatt g, BluetoothGattCharacteristic c, int status) {
            onMain(g, () -> {
                writing = false;
                if (status != BluetoothGatt.GATT_SUCCESS) fail("lost");
                else writeNext();
            });
        }

        @Override
        public void onCharacteristicChanged(BluetoothGatt g, BluetoothGattCharacteristic c) {
            byte[] value = c.getValue().clone();
            onMain(g, () -> {
                for (byte b : value) {                // forward whole lines so UTF-8 is never split
                    incoming.write(b);
                    if (b == '\n') {
                        listener.onEvent("data", "text", new String(incoming.toByteArray(), StandardCharsets.UTF_8));
                        incoming.reset();
                    } else if (incoming.size() > 4096) {
                        incoming.reset();
                    }
                }
            });
        }
    };
}
