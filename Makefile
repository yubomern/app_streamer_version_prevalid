CC = gcc

# Flags de compilation
CFLAGS = -Wall -Wextra -g \
  `pkg-config --cflags gstreamer-1.0 gstreamer-rtsp-server-1.0 glib-2.0 sqlite3` \
  `mysql_config --cflags`

# Flags de linkage
LDFLAGS = \
  `pkg-config --libs gstreamer-1.0 gstreamer-rtsp-server-1.0 glib-2.0 sqlite3` \
  `mysql_config --libs` \
  -lpthread -lgstrtsp-1.0

# Fichiers source
SRC = app_rtsp_server_prod_v4_auth_ban.c  loggerapp.c functions.c  app_log.c ipdevice.c logger.c udp_client.c rtsp_session.c lancecmd.c portnumber.c read_configsql.c loggerip.c login.c

# Objets
OBJ = $(SRC:.c=.o)

# Nom de l'excutable
TARGET = app_rtsp_server_prod_v4_auth_ban

# Regles
all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET) *.db *.log

install:
	cp $(TARGET) /usr/local/bin/

.PHONY: all clean install
