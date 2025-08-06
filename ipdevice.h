#ifndef IPDEVICE_H
#define IPDEVICE_H

#include <stdlib.h>
#include <unistd.h>       // close()
#include <sys/inotify.h>  // inotify
#include <pthread.h>      // threads

#define EVENT_IP ( sizeof (struct inotify_event) )
#define BUF_LEN_IP    ( 1024 * ( EVENT_IP + 16 ) )

/* Note: 2 << 10 is 2048 and 128 << 4 is 2048; adjust these as needed. */
#define MAX_DATA   (2 << 10)
#define BUF_SIZE   (128 << 4)
#define FALSEd     0
#define TRUEd      1

/* Use simple fixed-size arrays rather than arrays of char* */
typedef struct Data Data;
typedef struct Ip   Ip;

struct Data {
    int data_id;
    char ip_address[BUF_SIZE];
};

struct Ip {
    int  ip_node;
    char ip_address[BUF_SIZE];
    Data data;
};
typedef struct {
    int fd;
    char* filename;
} thread_data_t;

void* handle_file_change(void* arg);
int mainip(const char *filename);
/* 
 * The function expects a pointer to a char buffer with at least BUF_SIZE bytes.
 */
int  get_ip_address(char *ip_address);

#endif  /* IPDEVICE_H */
