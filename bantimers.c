#include <gst/gst.h>
#include <gst/rtsp-server/rtsp-server.h>
#include <string.h>

#define MAX_FAILED_ATTEMPTS 3

static GHashTable *failures;
static GHashTable *banned_ips;

static gboolean
remove_func (GstRTSPSessionPool * pool, GstRTSPSession * session,
             GstRTSPServer * server)
{
  return GST_RTSP_FILTER_REMOVE;
}

static gboolean
remove_sessions (GstRTSPServer * server)
{
  GstRTSPSessionPool *pool;

  g_print ("Removing all sessions\n");
  pool = gst_rtsp_server_get_session_pool (server);
  gst_rtsp_session_pool_filter (pool,
      (GstRTSPSessionPoolFilterFunc) remove_func, server);
  g_object_unref (pool);

  return FALSE;
}

static gboolean
timeout (GstRTSPServer * server)
{
  GstRTSPSessionPool *pool;

  pool = gst_rtsp_server_get_session_pool (server);
  gst_rtsp_session_pool_cleanup (pool);
  g_object_unref (pool);

  return TRUE;
}

static gboolean
auth_check (GstRTSPAuth *auth, GstRTSPContext *ctx, gpointer user_data)
{
  const gchar *ip = ctx->channel ? gst_rtsp_connection_get_ip(ctx->channel->conn) : NULL;
  if (!ip)
    return TRUE; // No IP found, allow by default

  if (g_hash_table_contains(banned_ips, ip)) {
    g_print("Rejected banned IP: %s\n", ip);
    return FALSE;
  }

  GstRTSPToken *token = ctx->token;
  if (!token) {
    guint *fail_count = g_hash_table_lookup(failures, ip);
    if (!fail_count) {
      fail_count = g_malloc(sizeof(guint));
      *fail_count = 1;
      g_hash_table_insert(failures, g_strdup(ip), fail_count);
    } else {
      (*fail_count)++;
      if (*fail_count >= MAX_FAILED_ATTEMPTS) {
        g_hash_table_insert(banned_ips, g_strdup(ip), GINT_TO_POINTER(1));
        g_print("IP %s has been banned after %d failed attempts\n", ip, *fail_count);
      }
    }
    g_print("Auth failed for IP: %s (%d attempts)\n", ip, *fail_count);
  }

  return TRUE; // Let the default handler decide the outcome
}

int main(int argc, char *argv[])
{
  GMainLoop *loop;
  GstRTSPServer *server;
  GstRTSPMountPoints *mounts;
  GstRTSPMediaFactory *factory;
  GstRTSPAuth *auth;
  GstRTSPToken *token;
  gchar *basic;

  gst_init (&argc, &argv);

  loop = g_main_loop_new (NULL, FALSE);

  // Initialize tracking tables
  failures = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
  banned_ips = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);

  server = gst_rtsp_server_new ();
  mounts = gst_rtsp_server_get_mount_points (server);

  // /test stream
  factory = gst_rtsp_media_factory_new ();
  gst_rtsp_media_factory_set_launch (factory, "( "
    "videotestsrc ! video/x-raw,width=352,height=288,framerate=15/1 ! "
    "x264enc ! rtph264pay name=pay0 pt=96 "
    "audiotestsrc ! audio/x-raw,rate=8000 ! "
    "alawenc ! rtppcmapay name=pay1 pt=97 )");

  gst_rtsp_mount_points_add_factory (mounts, "/test", factory);
  gst_rtsp_media_factory_add_role (factory, "user",
      GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
      GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, TRUE, NULL);
  gst_rtsp_media_factory_add_role (factory, "admin",
      GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
      GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, TRUE, NULL);
  gst_rtsp_media_factory_add_role (factory, "admin2",
      GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
      GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, FALSE, NULL);
  gst_rtsp_media_factory_add_role (factory, "anonymous",
      GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
      GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, FALSE, NULL);

  // /test2 stream
  factory = gst_rtsp_media_factory_new ();
  gst_rtsp_media_factory_set_launch (factory, "( "
    "videotestsrc ! video/x-raw,width=352,height=288,framerate=30/1 ! "
    "x264enc ! rtph264pay name=pay0 pt=96 )");

  gst_rtsp_mount_points_add_factory (mounts, "/test2", factory);
  gst_rtsp_media_factory_add_role (factory, "admin2",
      GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
      GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, TRUE, NULL);

  g_object_unref (mounts);

  auth = gst_rtsp_auth_new ();
  g_signal_connect(auth, "check", G_CALLBACK(auth_check), NULL);

  token = gst_rtsp_token_new (GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING, "anonymous", NULL);
  gst_rtsp_auth_set_default_token (auth, token);
  gst_rtsp_token_unref (token);

  token = gst_rtsp_token_new (GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING, "user", NULL);
  basic = gst_rtsp_auth_make_basic ("user", "password");
  gst_rtsp_auth_add_basic (auth, basic, token);
  g_free (basic);
  gst_rtsp_token_unref (token);

  token = gst_rtsp_token_new (GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING, "admin", NULL);
  basic = gst_rtsp_auth_make_basic ("admin", "power");
  gst_rtsp_auth_add_basic (auth, basic, token);
  g_free (basic);
  gst_rtsp_token_unref (token);

  token = gst_rtsp_token_new (GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING, "admin2", NULL);
  basic = gst_rtsp_auth_make_basic ("admin2", "power2");
  gst_rtsp_auth_add_basic (auth, basic, token);
  g_free (basic);
  gst_rtsp_token_unref (token);

  gst_rtsp_server_set_auth (server, auth);
  g_object_unref (auth);

  if (gst_rtsp_server_attach (server, NULL) == 0)
    goto failed;

  g_timeout_add_seconds (2, (GSourceFunc) timeout, server);
  g_timeout_add_seconds (10, (GSourceFunc) remove_sessions, server);

  g_print ("RTSP Server running:\n");
  g_print ("  rtsp://127.0.0.1:8554/test  (user/password, admin/power)\n");
  g_print ("  rtsp://127.0.0.1:8554/test2 (admin2/power2)\n");

  g_main_loop_run (loop);
  return 0;

failed:
  {
    g_print ("Failed to attach the server\n");
    return -1;
  }
}
