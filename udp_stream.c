#include <gst/gst.h>
#include <glib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sys/inotify.h>
#include <unistd.h>
#include <arpa/inet.h>

#define CONFIG_FILE "stream_config.txt"
#define EVENT_BUF_LEN (1024 * (sizeof(struct inotify_event) + 16))
#define UDP_PORT 5000
#define CLIENT_IP "127.0.0.1"

GstElement *pipeline, *source, *conv, *enc, *pay, *sink;
GMainLoop *loop;
char current_uri[1024] = {0};
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

// Read URI from config file
char* read_uri_from_config() {
    static char uri[1024];
    FILE *f = fopen(CONFIG_FILE, "r");
    if (!f) {
        perror("open config");
        return NULL;
    }
    if (fgets(uri, sizeof(uri), f)) {
        uri[strcspn(uri, "\r\n")] = 0;  // Remove newline
        char *equal = strchr(uri, '=');
        if (equal) return equal + 1;
    }
    fclose(f);
    return NULL;
}

// Callback for dynamic pads
void pad_added_handler(GstElement *src, GstPad *pad, gpointer user_data) {
    GstCaps *caps = gst_pad_get_current_caps(pad);
    if (!caps) return;

    const gchar *name = gst_structure_get_name(gst_caps_get_structure(caps, 0));
    if (g_str_has_prefix(name, "video")) {
        GstPad *sinkpad = gst_element_get_static_pad(conv, "sink");
        if (!gst_pad_is_linked(sinkpad)) {
            if (gst_pad_link(pad, sinkpad) != GST_PAD_LINK_OK) {
                g_printerr("Failed to link source pad to converter sink\n");
            }
        }
        gst_object_unref(sinkpad);
    }

    gst_caps_unref(caps);
}

// Watch config file for changes
void *inotify_thread(void *arg) {
    int fd = inotify_init();
    if (fd < 0) {
        perror("inotify_init");
        return NULL;
    }

    int wd = inotify_add_watch(fd, CONFIG_FILE, IN_MODIFY);
    char buffer[EVENT_BUF_LEN];

    while (1) {
        int len = read(fd, buffer, EVENT_BUF_LEN);
        if (len < 0) continue;

        char *new_uri = read_uri_from_config();
        if (new_uri && strcmp(current_uri, new_uri) != 0) {
            pthread_mutex_lock(&lock);
            g_object_set(G_OBJECT(source), "uri", new_uri, NULL);
            strncpy(current_uri, new_uri, sizeof(current_uri));
            pthread_mutex_unlock(&lock);
            printf("🔁 URI changed to: %s\n", new_uri);
        }
        sleep(1);
    }

    close(fd);
    return NULL;
}

// Periodic UDP notifier (optional)
void *udp_notify_thread(void *arg) {
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in client;

    client.sin_family = AF_INET;
    client.sin_port = htons(UDP_PORT);
    inet_aton(CLIENT_IP, &client.sin_addr);

    while (1) {
        sleep(10);
        sendto(sockfd, current_uri, strlen(current_uri), 0,
               (struct sockaddr *)&client, sizeof(client));
    }
}

int main(int argc, char *argv[]) {
    gst_init(&argc, &argv);

    char *uri = read_uri_from_config();
    if (!uri) {
        fprintf(stderr, "No URI found in config.\n");
        return 1;
    }
    strncpy(current_uri, uri, sizeof(current_uri));

    // GStreamer pipeline elements
    pipeline = gst_pipeline_new("video-pipeline");
    source = gst_element_factory_make("uridecodebin", "source");
    conv   = gst_element_factory_make("videoconvert", "conv");
    enc    = gst_element_factory_make("x264enc", "encoder");
    pay    = gst_element_factory_make("rtph264pay", "pay");
    sink   = gst_element_factory_make("udpsink", "sink");

    if (!pipeline || !source || !conv || !enc || !pay || !sink) {
        g_printerr("Failed to create GStreamer elements.\n");
        return -1;
    }

    g_object_set(source, "uri", uri, NULL);
    g_object_set(sink, "host", "127.0.0.1", "port", 5004, NULL); // VLC reads from this

    gst_bin_add_many(GST_BIN(pipeline), source, conv, enc, pay, sink, NULL);

    g_signal_connect(source, "pad-added", G_CALLBACK(pad_added_handler), NULL);

    if (!gst_element_link_many(conv, enc, pay, sink, NULL)) {
        g_printerr("Failed to link elements.\n");
        return -1;
    }

    // Start threads
    pthread_t t1, t2;
    pthread_create(&t1, NULL, inotify_thread, NULL);
    pthread_create(&t2, NULL, udp_notify_thread, NULL);

    // Start pipeline
    loop = g_main_loop_new(NULL, FALSE);
    gst_element_set_state(pipeline, GST_STATE_PLAYING);
    g_main_loop_run(loop);

    // Cleanup
    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(pipeline);
    return 0;
}
