#include <gst/rtsp-server/rtsp-server.h>
#include <gio/gio.h>

void kick_client_by_ip(GstRTSPServer *server, const gchar *ip_to_kick) {
    GstRTSPSessionPool *pool = gst_rtsp_server_get_session_pool(server);
    GList *sessions = gst_rtsp_session_pool_get_sessions(pool);
    for (GList *l = sessions; l != NULL; l = l->next) {
        GstRTSPSession *session = (GstRTSPSession *)l->data;
        const gchar *ip = gst_rtsp_session_get_connection_address(session);
        if (g_strcmp0(ip, ip_to_kick) == 0) {
            g_print("Removing session from IP: %s\n", ip);
            gst_rtsp_session_pool_remove(pool, session);
        }
    }
    g_list_free_full(sessions, (GDestroyNotify) gst_rtsp_session_unref);
    g_object_unref(pool);
}
