#include "loggerapp.h"
#include <pthread.h>
#include <gst/gst.h>

// Main program where the logger and GStreamer will be used
int main(int argc, char *argv[]) {
    // Initialize GStreamer
    gst_init(&argc, &argv);

    // Initialize logger
    Logger logger;
    if (logger_init(&logger, "logfile.log") != 0) {
        fprintf(stderr, "Error initializing logger\n");
        return -1;
    }

    // Create a new GStreamer pipeline
    GstElement *pipeline = gst_parse_launch("videotestsrc ! autovideosink", NULL);

    // Create a bus and add a callback to handle messages
    GstBus *bus = gst_element_get_bus(pipeline);
    gst_bus_add_watch(bus, bus_callback, &logger);

    // Start playing the pipeline
    gst_element_set_state(pipeline, GST_STATE_PLAYING);
    
    // Run the GStreamer main loop in a separate thread for concurrent logging
    pthread_t gstreamer_thread;
    pthread_create(&gstreamer_thread, NULL, (void *(*)(void *))gst_element_get_state, pipeline);

    // Wait for the pipeline to finish (simulate long-running task)
    gst_element_get_state(pipeline, NULL, NULL);

    // Clean up
    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(bus);
    gst_object_unref(pipeline);
    
    // Cleanup logger
    logger_cleanup(&logger);

    return 0;
}
