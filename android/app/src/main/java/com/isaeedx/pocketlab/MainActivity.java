package com.isaeedx.pocketlab;

import android.Manifest;
import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.os.Build;
import android.os.Bundle;
import android.webkit.JavascriptInterface;
import android.webkit.WebResourceRequest;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

import org.json.JSONException;
import org.json.JSONObject;

/** Hosts the bundled web UI and exposes BLE to it. Only local assets are ever loaded. */
public class MainActivity extends Activity implements BleLink.Listener {
    private static final int REQUEST_BLE = 1;
    private static final String HOME = "file:///android_asset/index.html";

    private WebView web;
    private BleLink ble;
    private boolean scanPending;

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        ble = new BleLink(this, this);
        web = new WebView(this);
        WebSettings settings = web.getSettings();
        settings.setJavaScriptEnabled(true);
        settings.setDomStorageEnabled(true);          // remembers the chosen language
        settings.setAllowContentAccess(false);
        web.addJavascriptInterface(new Bridge(), "AndroidBle");
        web.setWebViewClient(new WebViewClient() {
            @Override
            public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
                if (request.getUrl().toString().startsWith("file:///android_asset/")) return false;
                try {
                    startActivity(new Intent(Intent.ACTION_VIEW, request.getUrl()));
                } catch (ActivityNotFoundException ignored) {
                    // no browser installed
                }
                return true;
            }
        });
        setContentView(web);
        web.loadUrl(HOME);
    }

    private final class Bridge {                       // called on a WebView thread
        @JavascriptInterface public void scan() { runOnUiThread(MainActivity.this::startScan); }
        @JavascriptInterface public void connect(String address) { runOnUiThread(() -> ble.connect(address)); }
        @JavascriptInterface public void write(String text) { runOnUiThread(() -> ble.write(text)); }
        @JavascriptInterface public void disconnect() { runOnUiThread(ble::close); }
    }

    private String[] permissions() {
        return Build.VERSION.SDK_INT >= 31
                ? new String[] {Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT}
                : new String[] {Manifest.permission.ACCESS_FINE_LOCATION};
    }

    private void startScan() {
        for (String permission : permissions()) {
            if (checkSelfPermission(permission) != PackageManager.PERMISSION_GRANTED) {
                scanPending = true;
                requestPermissions(permissions(), REQUEST_BLE);
                return;
            }
        }
        ble.scan();
    }

    @Override
    public void onRequestPermissionsResult(int code, String[] names, int[] results) {
        if (code != REQUEST_BLE || !scanPending) return;
        scanPending = false;
        boolean granted = results.length > 0;
        for (int result : results) granted &= result == PackageManager.PERMISSION_GRANTED;
        if (granted) ble.scan();
        else onEvent("error", "code", "permission");
    }

    /** Forwards an event to PL.fromNative() in the page. */
    @Override
    public void onEvent(String type, Object... pairs) {
        JSONObject json = new JSONObject();
        try {
            json.put("type", type);
            for (int i = 0; i + 1 < pairs.length; i += 2) json.put((String) pairs[i], pairs[i + 1]);
        } catch (JSONException e) {
            return;
        }
        // JSONObject escapes quotes; two Unicode line separators are replaced for older WebViews.
        String literal = json.toString().replace((char) 0x2028, ' ').replace((char) 0x2029, ' ');
        runOnUiThread(() -> web.evaluateJavascript("window.PL && PL.fromNative(" + literal + ")", null));
    }

    @Override
    @SuppressWarnings("deprecation")
    public void onBackPressed() {
        if (web.canGoBack()) web.goBack();
        else super.onBackPressed();
    }

    @Override
    protected void onDestroy() {
        ble.close();
        web.destroy();
        super.onDestroy();
    }
}
