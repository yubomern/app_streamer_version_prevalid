#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 1024
#define CONFIG_FILE "config.txt"


typedef struct Myfilelogg Myfilelogg ; 
struct Myfilelogg{
      char *filelog   ;

} ;
static Myfilelogg myfilelogg ;
extern pthread_mutex_t mutexlog; // Declare with extern
extern int flag_auth;             // Declare with extern
extern char usernamelog[50];      // Declare with extern
extern char passwordlog[50];      // Declare with extern
extern int flag_ip;               // Declare with extern
extern char *authorized_ips[10];  // Declare with extern
extern int ip_countlog;           // Declare with externvoid *watcher_thread(void *arg) ;
void read_config() ;
void *watcher_thread(void *arg);
