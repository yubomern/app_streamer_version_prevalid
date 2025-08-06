#include <gst/gst.h>
#include <gst/rtsp-server/rtsp-server.h>

static void on_client_connected(GstRTSPServer *server, GstRTSPClient *client, gpointer user_data) {
    GstRTSPConnection *conn = gst_rtsp_client_get_connection(client);
    if (!conn)
        return;

    const gchar *ip = gst_rtsp_connection_get_ip(conn);
    g_print("New client connected from IP: %s\n", ip);

    // You could also add the IP to a global GList or array here
    // For example: g_list_append(ip_list, g_strdup(ip));

    gst_object_unref(conn); // release the connection reference
}

int main(int argc, char *argv[]) {
    gst_init(&argc, &argv);

    GstRTSPServer *server = gst_rtsp_server_new();
    GstRTSPMountPoints *mounts = gst_rtsp_server_get_mount_points(server);

    GstRTSPMediaFactory *factory = gst_rtsp_media_factory_new();
    gst_rtsp_media_factory_set_launch(factory,
        "( videotestsrc is-live=true ! x264enc ! rtph264pay name=pay0 pt=96 )");

    gst_rtsp_mount_points_add_factory(mounts, "/test", factory);
    g_object_unref(mounts);

    // Connect to client-connected signal (callback-based, no loop)
    g_signal_connect(server, "client-connected", (GCallback)on_client_connected, NULL);

    gst_rtsp_server_attach(server, NULL);
    g_print("RTSP server is live at rtsp://127.0.0.1:8554/test\n");

    // Mainloop needed to keep the server running
    GMainLoop *loop = g_main_loop_new(NULL, FALSE);
    g_main_loop_run(loop);

    return 0;
}
