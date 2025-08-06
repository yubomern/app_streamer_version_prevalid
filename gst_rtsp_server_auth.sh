gcc gst_rtsp_server_auth.c -o rtsp_server $(pkg-config --cflags --libs gstreamer-1.0 gstreamer-rtsp-server-1.0)  -lgstrtsp-1.0
