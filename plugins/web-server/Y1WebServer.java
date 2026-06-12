package org.rockbox.y1.webui;

import fi.iki.elonen.NanoHTTPD;
import org.json.*;

import java.io.*;
import java.util.*;

/**
 * Y1WebServer - Browser-based management for Rockbox Y1
 *
 * Built on NanoHTTPD (Java embedded HTTP server).
 * Serves a REST API for device status, music library, file upload,
 * and playlist management.
 *
 * To build: include NanoHTTPD as dependency (or embed nanohttpd.jar)
 * Target: Android library (.aar) or standalone APK
 */
public class Y1WebServer extends NanoHTTPD {

    private static final String UPLOAD_DIR = "/sdcard/Music/Uploads/";
    private static final int MAX_UPLOAD_MB = 500;

    public Y1WebServer(int port) {
        super(port);
    }

    @Override
    public Response serve(IHTTPSession session) {
        String uri = session.getUri();
        Method method = session.getMethod();

        switch (uri) {
            case "/api/status":
                return jsonResponse(getDeviceStatus());

            case "/api/library":
                return jsonResponse(getMusicLibrary());

            case "/api/upload":
                if (method == Method.POST) {
                    return handleFileUpload(session);
                }
                return newFixedLengthResponse(Response.Status.BAD_REQUEST,
                    MIME_PLAINTEXT, "POST required");

            case "/api/playlist":
                return handlePlaylist(session);

            case "/":
                return serveStatic("/index.html");
        }

        return newFixedLengthResponse(Response.Status.NOT_FOUND,
            MIME_PLAINTEXT, "Not Found");
    }

    /* ------------------------------------------------------------------ */
    /* API endpoints                                                        */
    /* ------------------------------------------------------------------ */

    private JSONObject getDeviceStatus() {
        JSONObject status = new JSONObject();
        status.put("battery", getBatteryLevel());
        status.put("storage_free_gb", getFreeStorage() / 1e9);
        status.put("now_playing", getNowPlaying());
        status.put("bluetooth", getBtStatus());
        status.put("wifi", getWifiStatus());
        return status;
    }

    private JSONObject getMusicLibrary() {
        JSONObject library = new JSONObject();
        /* TODO: Scan /sdcard/Music/ and return tracks/albums/artists */
        library.put("tracks", new JSONArray());
        library.put("albums", new JSONArray());
        library.put("artists", new JSONArray());
        return library;
    }

    private Response handlePlaylist(IHTTPSession session) {
        /* TODO: GET = list playlists, POST = create/update, DELETE = remove */
        JSONObject result = new JSONObject();
        result.put("playlists", new JSONArray());
        return jsonResponse(result);
    }

    /* ------------------------------------------------------------------ */
    /* File upload                                                          */
    /* ------------------------------------------------------------------ */

    private Response handleFileUpload(IHTTPSession session) {
        /* Handle multipart file upload to /sdcard/Music/Uploads/ */
        /* Return JSON with upload progress and result */

        Map<String, String> files = new HashMap<>();
        try {
            session.parseBody(files);
        } catch (IOException | ResponseException e) {
            JSONObject error = new JSONObject();
            error.put("success", false);
            error.put("error", e.getMessage());
            return jsonResponse(error, Response.Status.INTERNAL_ERROR);
        }

        /* Ensure upload directory exists */
        File uploadDir = new File(UPLOAD_DIR);
        if (!uploadDir.exists()) {
            uploadDir.mkdirs();
        }

        /* Check available space */
        long freeSpace = uploadDir.getFreeSpace();
        long maxBytes = (long) MAX_UPLOAD_MB * 1024 * 1024;

        JSONObject result = new JSONObject();
        JSONArray uploaded = new JSONArray();
        JSONArray failed = new JSONArray();

        for (Map.Entry<String, String> entry : files.entrySet()) {
            String tempPath = entry.getValue();
            String filename = entry.getKey();

            if (tempPath == null || filename == null) {
                continue;
            }

            File tempFile = new File(tempPath);
            long fileSize = tempFile.length();

            if (fileSize > maxBytes) {
                JSONObject err = new JSONObject();
                err.put("file", filename);
                err.put("reason", "File exceeds " + MAX_UPLOAD_MB + "MB limit");
                failed.put(err);
                continue;
            }

            if (fileSize > freeSpace) {
                JSONObject err = new JSONObject();
                err.put("file", filename);
                err.put("reason", "Insufficient storage");
                failed.put(err);
                continue;
            }

            File destFile = new File(uploadDir, filename);
            boolean moved = tempFile.renameTo(destFile);

            if (moved) {
                JSONObject ok = new JSONObject();
                ok.put("file", filename);
                ok.put("size", fileSize);
                ok.put("path", destFile.getAbsolutePath());
                uploaded.put(ok);
                freeSpace -= fileSize;
            } else {
                JSONObject err = new JSONObject();
                err.put("file", filename);
                err.put("reason", "Failed to move file");
                failed.put(err);
            }
        }

        result.put("success", failed.length() == 0);
        result.put("uploaded", uploaded);
        result.put("failed", failed);
        result.put("upload_dir", UPLOAD_DIR);

        return jsonResponse(result);
    }

    /* ------------------------------------------------------------------ */
    /* Static file serving                                                  */
    /* ------------------------------------------------------------------ */

    private Response serveStatic(String path) {
        /* TODO: Serve embedded web UI assets (index.html, CSS, JS) */
        String html = "<html><head><title>Y1 Web Manager</title></head>"
            + "<body><h1>Rockbox Y1 Web Manager</h1>"
            + "<p>API endpoints:</p><ul>"
            + "<li><a href='/api/status'>/api/status</a></li>"
            + "<li><a href='/api/library'>/api/library</a></li>"
            + "<li>POST /api/upload</li>"
            + "<li>/api/playlist</li>"
            + "</ul></body></html>";
        return newFixedLengthResponse(Response.Status.OK, "text/html", html);
    }

    /* ------------------------------------------------------------------ */
    /* Helpers                                                              */
    /* ------------------------------------------------------------------ */

    private Response jsonResponse(JSONObject obj) {
        return newFixedLengthResponse(Response.Status.OK,
            "application/json", obj.toString());
    }

    private Response jsonResponse(JSONObject obj, Response.Status status) {
        return newFixedLengthResponse(status,
            "application/json", obj.toString());
    }

    /* ------------------------------------------------------------------ */
    /* Stubs - platform-specific implementations                            */
    /* ------------------------------------------------------------------ */

    private int getBatteryLevel() {
        /* TODO: Query Android BatteryManager */
        return 100;
    }

    private long getFreeStorage() {
        /* TODO: Query StatFs for /sdcard free space */
        File sdcard = new File("/sdcard");
        return sdcard.getFreeSpace();
    }

    private String getNowPlaying() {
        /* TODO: Query Rockbox service for current track */
        return "Unknown";
    }

    private String getBtStatus() {
        /* TODO: Query BluetoothAdapter */
        return "disconnected";
    }

    private String getWifiStatus() {
        /* TODO: Query WifiManager */
        return "unknown";
    }
}
