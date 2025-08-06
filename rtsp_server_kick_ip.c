#include <gst/gst.h>
#include <gst/rtsp-server/rtsp-server.h>
#include <gio/gio.h>

#define KICK_IP "152.228.142.4"  // Change to the IP you want to block

// Called when a client connects
static void client_connected(GstRTSPServer *server, GstRTSPClient *client, gpointer user_data) {
    GstRTSPConnection *conn = gst_rtsp_client_get_connection(client);
    const gchar *ip = gst_rtsp_connection_get_ip(conn);

    g_print("[INFO] Client connected from IP: %s\n", ip);

    if (g_strcmp0(ip, KICK_IP) == 0) {
        g_print("[BLOCK] Kicking client from IP: %s\n", ip);
        gst_rtsp_client_close(client);
    }
}

int main(int argc, char *argv[]) {
    gst_init(&argc, &argv);

    // Create RTSP server and set port
    GstRTSPServer *server = gst_rtsp_server_new();
    gst_rtsp_server_set_service(server, "8556");

    // Connect to client-connected signal
    g_signal_connect(server, "client-connected", G_CALLBACK(client_connected), NULL);

    // Create mount points and media factory
    GstRTSPMountPoints *mounts = gst_rtsp_server_get_mount_points(server);
    GstRTSPMediaFactory *factory = gst_rtsp_media_factory_new();

    // Create test stream
    gst_rtsp_media_factory_set_launch(factory,
        "( videotestsrc is-live=true ! x264enc tune=zerolatency ! rtph264pay name=pay0 pt=96 )");

    // Mount the factory on /test
    gst_rtsp_mount_points_add_factory(mounts, "/test", factory);
    g_object_unref(mounts);

    // Attach server to main context
    if (gst_rtsp_server_attach(server, NULL) == 0) {
        g_printerr("Failed to attach RTSP server\n");
        return -1;
    }

    g_print("RTSP Server running at rtsp://<your-ip>:8556/test\n");

    // Start main loop
    GMainLoop *loop = g_main_loop_new(NULL, FALSE);
    g_main_loop_run(loop);

    return 0;
}
