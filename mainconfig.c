#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <sys/inotify.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

#define CONFIG_FILE "stream8556.txt"
#define BUF_LEN (1024)
#define EVENT_SIZE  (sizeof(struct inotify_event))
#define EVENT_BUF_LEN     (1024 * (EVENT_SIZE + 16))

jmp_buf jump_buffer;

typedef struct {
    char stream_uri[256];
    char overlay_text[256];
    char key[128];  // external key
} Config;

static Config config;  // static variable to hold the config

// Simulated try-catch using setjmp/longjmp
#define TRY if (setjmp(jump_buffer) == 0)
#define CATCH else
#define THROW longjmp(jump_buffer, 1)

// Load config from file
void load_config(const char* filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        perror("fopen");
        THROW;
    }

    char line[256];
    while (fgets(line, sizeof(line), file)) {
        if (strncmp(line, "stream_uri=", 11) == 0) {
            sscanf(line, "stream_uri=%255[^\n]", config.stream_uri);
        } else if (strncmp(line, "overlay_text=", 13) == 0) {
            sscanf(line, "overlay_text=%255[^\n]", config.overlay_text);
        } else if (strncmp(line, "key=", 4) == 0) {
            sscanf(line, "key=%127[^\n]", config.key);
        }
    }
    fclose(file);
}

// Print current config
void print_config() {
    printf("\n--- Current Config ---\n");
    printf("Stream URI:    %s\n", config.stream_uri);
    printf("Overlay Text:  %s\n", config.overlay_text);
    printf("External Key:  %s\n", config.key);
    printf("----------------------\n");
}

// Monitor config file for changes
void watch_config_file(const char *filename) {
    int fd = inotify_init1(IN_NONBLOCK);
    if (fd < 0) {
        perror("inotify_init");
        THROW;
    }

    int wd = inotify_add_watch(fd, filename, IN_MODIFY);
    if (wd == -1) {
        perror("inotify_add_watch");
        close(fd);
        THROW;
    }

    char buffer[EVENT_BUF_LEN];

    printf("Watching '%s' for changes...\n", filename);
    while (1) {
        int length = read(fd, buffer, EVENT_BUF_LEN);
        if (length < 0 && errno != EAGAIN) {
            perror("read");
            break;
        }

        if (length > 0) {
            int i = 0;
            while (i < length) {
                struct inotify_event *event = (struct inotify_event *) &buffer[i];
                if (event->mask & IN_MODIFY) {
                    printf("\n[+] Config file modified. Reloading...\n");
                    load_config(filename);
                    print_config();
                }
                i += EVENT_SIZE + event->len;
            }
        }

        usleep(500000);  // sleep 500ms
    }

    inotify_rm_watch(fd, wd);
    close(fd);
}

int main(int argc , const char *argv[]) {
    if(argc < 2 ) {perror("error opened file " )  ; return -1 ; }
    TRY {
        printf("Loading initial config from %s...\n", CONFIG_FILE);
        load_config(CONFIG_FILE);
        print_config();
        
        watch_config_file(argv[1]);
    }
    CATCH {
        fprintf(stderr, "[-] An error occurred during execution. Exiting...\n");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
