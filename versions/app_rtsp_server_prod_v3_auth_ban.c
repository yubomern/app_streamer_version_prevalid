#include <gst/gst.h>
#include <gst/rtsp-server/rtsp-server.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <locale.h>
#include <glib.h>
#include <sys/inotify.h>
#include <errno.h>
#include <limits.h>
#include <sys/time.h>
#include <signal.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <mysql/mysql.h>
#include <gst/rtsp/rtsp.h>


#include "ipdevice.h"
#include "lancecmd.h"
#include "rtsp_session.h"
#include "udp_client.h"
#include "mysqlconn.h"
//#include "sqlinsert.h"
#include "portnumber.h"
#include "loggerip.h"
//login 
#include "login.h"

#define BANNED_IP_FILE "bannedip.txt"
#define TEXT_OVERLAY_PROPERTIES "line-align-mode=baseline line-alignment=center wrap-mode=word wrap=true"

#define DEFAULT_RTSP_PORT_STR "8554"
#define LOG_FILE_CLIENT "app_client_v2.log"
#define AUTHORIZED_IP "192.168.1.100" // IP 
#define DB_TABLE "audit_log"
#define MAX_ALLOWED_IPS 100
#define MAX_IP_LENGTH 64
#define DEFAULT_LATENCY_MS 2
#define MAX_LENGTH_TEXT_OVERLAY 70
#define BANNED_AUTH "bannedauth.txt" 
#define MAX_IPS 100
#define IP_LENGTH 64

#define WIDTH  1920
#define HEIGHT 1080
#define FRAMERATE "30/1"
#define BASE_FONT_SIZE  12 // Scaled up for 1080p from original 24 for 480p
#define TEXT_PADDING 2 // Increased padding for larger resolution
const int flag_auth_old =0;
char *filename = "stream_config.txt";

int flag_shadow=0 ;  
static gchar *ip_sig1;
static int current_user  =  -1, current_token =  -1 ;


// Define constants for MySQL connection parameters
#define DB_HOST "voip.alip.be"
#define DB_USER "u_flux_RSTP"
#define DB_PASS "#flux_RSTP#!!"
#define DB_NAME "EAGLE_local"

#define LOG_FILE "connection_log.txt"
#define AUTH_FILE "bannedip.txt"
#define LOG_FILE_IP "log.txt"
#define BAN_FILE "ip.txt"
//ip file
#define AUTHORIZED_IPS_FILE AUTH_FILE
#define BAN_LOG_FILE "ban.txt"
#define RETRY 3
#define STREAM_URL_FILE "stream_url.txt"
#define MAX_AFFECTED_ID_LENGTH 10
#define TENTATIVE "tentative_log.txt"
#define MAX_ALLOWED_IPS 100
#define MAX_IP_LENGTH 64

char allowed_ips[MAX_ALLOWED_IPS][MAX_IP_LENGTH];
int allowed_ip_count = 0;

MYSQL *conn;

void rtsp_client_disconnect(GstRTSPClient *client, gpointer user_data);
void rtsp_client_connected (GstRTSPServer *gstrtspserver,GstRTSPClient *client, gpointer user_data);
ClientConnection* create_client_connection(const gchar *ip_address, const char *timeBuff);
void free_client_connection(ClientConnection *conStr);
void log_event(const gchar *ip, const gchar *event);
void banned_auth_add (const char  *ip ) 
{
  FILE *mfile  =NULL  ; 

  mfile  =fopen (AUTH_FILE, "a+" ) ;
  if(!mfile  ) {perror ("error open file " ); return ;}
  fprintf(mfile  , "%s \n"  ,  ip ) ;
} 
int looger_ip(const  char *ip) {
     FILE *file = NULL  ;
     file =fopen("ips_connected.txt","a+") ;
     if(!file) {
         perror("error open file");
         return 0 ;
     }
     fprintf(file , "ips connected  is  %s  \n"  ,  ip) ;
     fclose(file) ;
    return  1 ;
}

// Initialize MySQL connection
MYSQL* init_mysql() {
    MYSQL *conn = mysql_init(NULL);
    if (conn == NULL) {
        fprintf(stderr, "MySQL initialization failed.\n");
        return NULL;
    }
    if (mysql_real_connect(conn, DB_HOST, DB_USER, DB_PASS, DB_NAME, 0, NULL, 0) == NULL) {
        fprintf(stderr, "MySQL connection failed: %s\n", mysql_error(conn));
        mysql_close(conn);
        return NULL;
    }
    return conn;
}

// Function to trim newline and carriage return characters
void trim_newline(char *str) {
    size_t len = strlen(str);
    while(len > 0 && (str[len-1] == '\n' || str[len-1] == '\r')) {
        str[--len] = '\0';
    }
}

// Load banned IPs from ip.txt
int load_banned_ips(char banned_ips[MAX_IPS][IP_LENGTH]) {
    FILE *file = fopen(BAN_FILE, "r");
    if (!file) {
        perror("Failed to open ip.txt");
        return 0;
    }

    int count = 0;
    while (fgets(banned_ips[count], IP_LENGTH, file) && count < MAX_IPS) {
        trim_newline(banned_ips[count]);
        count++;
    }


    fclose(file);
    return count;
}


pthread_mutex_t ip_list_mutex = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
    const char *filename;
} LoadIPsArgs;

typedef struct {
    const char *ip_to_check;
    int result;
} CheckIPArgs;
typedef struct {
    char  *ip ;
    int app_nd ;
}AppIplog;

typedef struct {
    int index;
    const gchar* uri;
} StreamArgs;


typedef struct {
    gchar *stream1_uri;
    gchar *stream2_uri;
    gint switch_interval;
    guint text_color;
    gchar *config_filename;
    gchar *text_filename;
    GstRTSPMediaFactory *factory;
    GMutex lock;
    guint port  ;
    gint latency_ms;
    GstElement *selector;
    GstElement *pipeline;
    GstElement *textoverlay;
    GstElement *src1_uridecodebin;
    GstElement *src2_uridecodebin;
    gboolean current_video_is_stream2;
    GMainLoop *loop;
    GstRTSPServer *server;
    gchar *rtspip ;
    gchar *rtspconnectip ;
    gchar *rtsponip ;
    gchar * username ; 
    gchar *password  ;
    gint flag_auth ;
    gboolean source1_ready;
    gboolean source2_ready;
    pthread_t logger_thread_handle;
    pthread_t overlay_thread_handle;
    pthread_t logger_thread;
    pthread_t overlay_thread;
    pthread_t config_thread_handle;
    pthread_t source1_thread;
    pthread_t source2_thread;
    char current_stream_url[512];

} AppState;

static AppState app_state = {0};

static int ip_banned_number   = 0; 
static GstRTSPAuth *auth_rtsp; 



#define MAX_AUTH_ATTEMPTSAPP 3
#define BAN_TIME_SECONDS 300 // 5 minutes

gboolean read_config_auth_file_app(const gchar *filename, gchar **username, gchar **password, gint *flag_auth) 
{
    FILE *file = fopen(filename, "r");
    if (!file) {
        g_printerr("Error: Could not open config file %s\n", filename);
        return FALSE;
    }
    #define LINE_STR_AUTH  2048
    char line[LINE_STR_AUTH];
    gchar *tmp1 = NULL, *tmp2 = NULL;
    gint tmp_flag = 0;
    const char * tagname  ="username="  ;
    const char *tagpass  ="password=" ;
    const char *tagflag ="flag_auth=";
    int tagname_len  = strlen(tagname) ;
    int tagpass_len  = strlen(tagpass) ; 
    int tagflag_len = strlen(tagflag);
    while (fgets(line, sizeof(line), file) ){
        if (strncmp(line, tagname, tagname_len) == 0) {
            g_free(tmp1);
            tmp1 = g_strdup(line + tagname_len);
        } else if (strncmp(line, tagpass, tagpass_len) == 0) {
            g_free(tmp2);
            tmp2 = g_strdup(line + tagpass_len);
        } else if (strncmp(line, tagflag, tagflag_len) == 0) {
            tmp_flag = atoi(line + tagflag_len);
        
        }
        
    }
    fclose(file);

    if (tmp1) tmp1[strcspn(tmp1, "\r\n")] = 0;
    if (tmp2) tmp2[strcspn(tmp2, "\r\n")] = 0;

    if (tmp1 && tmp1[0] != '\0' && tmp2 && tmp2[0] != '\0' && tmp_flag > 0 ) {
        *username = tmp1;
        *password = tmp2;
        *flag_auth = tmp_flag;
        app_state.username = tmp1;
        app_state.password = tmp2 ;

       
        return TRUE;
    }

    g_warning("Config file '%s' is missing required fields (username, password, flag_auth) or has invalid values.", filename);
    g_free(tmp1);
    g_free(tmp2);
    return FALSE;



}


typedef struct {
    gchar *ip;
    guint failed_attempts;
    time_t ban_time;
} ClientInfo;

static GHashTable *banned_ips = NULL;
static GHashTable *client_auth_attempts = NULL;
static GMutex mutex;

static  gchar *valid_username = "admin";
static  gchar *valid_password = "password";




static void
init_hashtables(void) {
    banned_ips = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    client_auth_attempts = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
    g_mutex_init(&mutex);
}

static gboolean
is_ip_banned_auth(const gchar *ip) {
    g_mutex_lock(&mutex);
    time_t *ban_time = g_hash_table_lookup(banned_ips, ip);
    g_mutex_unlock(&mutex);
    
    if (ban_time) {
        time_t now = time(NULL);
        if (now < *ban_time) {
            return TRUE;
        } else {
            // Ban expired, remove it
            g_mutex_lock(&mutex);
            g_hash_table_remove(banned_ips, ip);
            g_mutex_unlock(&mutex);
            return FALSE;
        }
    }
    return FALSE;
}

static void
ban_ip(const gchar *ip) {
    time_t ban_time = time(NULL) + BAN_TIME_SECONDS;
    time_t *ban_time_ptr = g_new(time_t, 1);
    *ban_time_ptr = ban_time;
    
    g_mutex_lock(&mutex);
    g_hash_table_insert(banned_ips, g_strdup(ip), ban_time_ptr);
    g_hash_table_remove(client_auth_attempts, ip); // Clear failed attempts
    g_mutex_unlock(&mutex);
    
    g_print("Banned IP: %s for %d seconds\n", ip, BAN_TIME_SECONDS);
}

static gboolean
check_auth(const gchar *ip, const gchar *username, const gchar *password) {
    if (is_ip_banned_auth(ip)) {
        g_print("Rejected banned IP: %s\n", ip);
        return FALSE;
    }
    
    if (strcmp(username, app_state.username) != 0 || strcmp(password, app_state.password) != 0) {
        g_mutex_lock(&mutex);
        ClientInfo *info = g_hash_table_lookup(client_auth_attempts, ip);
        
        if (!info) {
            info = g_new0(ClientInfo, 1);
            info->ip = g_strdup(ip);
            info->failed_attempts = 1;
            g_hash_table_insert(client_auth_attempts, g_strdup(ip), info);
        } else {
            info->failed_attempts++;
        }
        
        g_print("Failed auth attempt %d/%d from IP: %s\n", 
               info->failed_attempts, MAX_AUTH_ATTEMPTSAPP, ip);
        
        if (info->failed_attempts >= MAX_AUTH_ATTEMPTSAPP) {
            ban_ip(ip);
        }
        
        g_mutex_unlock(&mutex);
        return FALSE;
    }
    
    // Successful auth - reset attempts
    g_mutex_lock(&mutex);
    g_hash_table_remove(client_auth_attempts, ip);
    g_mutex_unlock(&mutex);
    
    return TRUE;
}









// Function to generate a random string (alphanumeric)
void generate_random_string(char *str, size_t length) {
    const char charset[] = "0123456789";
    for (size_t i = 0; i < length - 1; i++) {
        str[i] = charset[rand() % (sizeof(charset) - 1)];
    }
    str[length - 1] = '\0';  // Null terminate the string
}






/*
login functions
*/


static gboolean remove_func(GstRTSPSessionPool *pool, GstRTSPSession *session, GstRTSPServer *server) {
    return GST_RTSP_FILTER_REMOVE;
}

static gboolean remove_sessions(GstRTSPServer *server) {
    GstRTSPSessionPool *pool;
    g_print("Removing all sessions\n");
    pool = gst_rtsp_server_get_session_pool(server);
    gst_rtsp_session_pool_filter(pool, (GstRTSPSessionPoolFilterFunc) remove_func, server);
    g_object_unref(pool);
    return FALSE;
}

static gboolean timeoutcustom(GstRTSPServer *server) {
    GstRTSPSessionPool *pool;
    pool = gst_rtsp_server_get_session_pool(server);
    gst_rtsp_session_pool_cleanup(pool);
    g_object_unref(pool);
    return TRUE;
}



// Function to generate a random user_id (integer)
int generate_random_user_id() {
    return rand() % 1000 + 1;  // Generates a random number between 1 and 1000
}


void *load_allowed_ips_thread(void *args) {
    LoadIPsArgs *params = (LoadIPsArgs *)args;

    FILE *file = fopen(params->filename, "r");
    if (!file) {
        printf("[ERROR] Could not open IP whitelist file: %s\n", params->filename);
        pthread_exit(NULL);
    }

    pthread_mutex_lock(&ip_list_mutex);
    allowed_ip_count = 0;

    char buffer[256];
    while (fgets(buffer, sizeof(buffer), file) && allowed_ip_count < MAX_ALLOWED_IPS) {
        buffer[strcspn(buffer, "\r\n")] = 0;
        if (strlen(buffer) > 0) {
            strncpy(allowed_ips[allowed_ip_count++], buffer, MAX_IP_LENGTH - 1);
        }
    }

    pthread_mutex_unlock(&ip_list_mutex);
    fclose(file);
    pthread_exit(NULL);
}

void *is_ip_allowed_thread(void *args) {
    CheckIPArgs *params = (CheckIPArgs *)args;
    params->result = 0;

    pthread_mutex_lock(&ip_list_mutex);
    for (int i = 0; i < allowed_ip_count; i++) {
        printf("[DEBUG] Comparing with: %s\n", allowed_ips[i]);
        if (strcmp(allowed_ips[i], params->ip_to_check) == 0) {
            params->result = 1;
            break;
        }
    }
    pthread_mutex_unlock(&ip_list_mutex);

    pthread_exit(NULL);
}

int checkip (CheckIPArgs check_args ){

   
    pthread_t load_thread, check_thread;
    FILE *filelog  = NULL ;

    filelog = fopen(BAN_LOG_FILE,"a+") ;
    int flag_file = 1 ;
    if(!filelog){
        perror("error open file");
        flag_file = -1;
    }

    LoadIPsArgs load_args = { AUTH_FILE };
    pthread_create(&load_thread, NULL, load_allowed_ips_thread, &load_args);
    pthread_join(load_thread, NULL);  // Wait until IPs are loaded

     
    pthread_create(&check_thread, NULL, is_ip_allowed_thread, &check_args);
    pthread_join(check_thread, NULL);

    if (check_args.result)
        if(flag_file == 1)
        fprintf( filelog, "[INFO] IP  %s is allowed\n" , check_args.ip_to_check);
        else printf("[INFO] IP is allowed\n");
    else
        if(flag_file == 1)
        fprintf( filelog, "[INFO] IP %s is NOT allowed\n" , check_args.ip_to_check);
        else 
        printf("[INFO] IP is NOT allowed\n");

    fclose(filelog);

}


int load_allowed_ips(const char *filename) {
    FILE *filelog  = NULL ;

    filelog = fopen(BAN_LOG_FILE,"a+") ;
    int flag_file = 1 ;
    if(!filelog){
        perror("error open file");
        flag_file = -1;
    }

    FILE *file = fopen(filename, "r");
    if (!file) {
        g_printerr("[ERROR] Could not open IP whitelist file: %s\n", filename);
        return 0;
    }

    allowed_ip_count = 0;
    char buffer[256];
    while (fgets(buffer, sizeof(buffer), file) && allowed_ip_count < MAX_ALLOWED_IPS) {
        buffer[strcspn(buffer, "\r\n")] = 0;
        if (strlen(buffer) > 0) {
            strncpy(allowed_ips[allowed_ip_count++], buffer, MAX_IP_LENGTH - 1);
        }
    }
    if(flag_auth)
    fprintf(filelog,"%s %s" , allowed_ips[0] ,  allowed_ips[1]);
    
    fclose(file);
    fclose (filelog);
    return 1;
}
// Check if IP is allowed
int is_ip_allowed_protocol(const char *ip) {
    for (int i = 0; i < allowed_ip_count; i++) {
        printf("%s" , allowed_ips[i] );
        if (strcmp(allowed_ips[i], ip) == 0) {
            return 1;
        }
    }
    return 0;
}

int is_ip_authorized_file(const char* client_ip) {
    FILE *auth_file = fopen(AUTH_FILE, "r");
    if (!auth_file) return 0;

    char line[64];
    int authorized = 0;

    while (fgets(line, sizeof(line), auth_file)) {
        line[strcspn(line, "\n")] = 0;
        if (strcmp(line, client_ip) == 0) {
            authorized = 1;
            break;
        }
    }

    fclose(auth_file);
    return authorized;
}
// Journaliser les IP non autoris es dans ban.txt
void log_unauthorized_access_file(const char* ip) {
    FILE *ban = fopen(BAN_LOG_FILE, "a+");
    if (ban) {
        fprintf(ban, "[%ld] UNAUTHORIZED ACCESS from IP: %s\n", time(NULL), ip);
        fclose(ban);
    }
   
}

// Function to log messages to a file
void log_messagesql(const char *message) {
    FILE *logfile = fopen(LOG_FILE, "a+");
    if (logfile == NULL) {
        perror("Failed to open log file!");
        return;
    }
    fprintf(logfile, "%s\n", message);
    fclose(logfile);
}


int main_datainsert(const char *event_time   , int user_id , const char *ip_address ,  const char  *event_description , const char *event_type ,const char *status ,  const char *affected_table, int affected_id ) {
    // Initialize MySQL connection
    MYSQL *conn = mysql_init(NULL);
    if (conn == NULL) {
        log_messagesql("MySQL initialization failed.");
        exit(EXIT_FAILURE);
    }

    // Connect to the database
    if (mysql_real_connect(conn, DB_HOST, DB_USER, DB_PASS, DB_NAME, 0, NULL, 0) == NULL) {
        log_messagesql("MySQL connection failed.");
        log_messagesql(mysql_error(conn));
        mysql_close(conn);
        exit(EXIT_FAILURE);
    }

   
    // Insert data
    if (insert_data(conn, event_time, user_id, ip_address, event_type, event_description, status, affected_table, affected_id) != 0) {
        log_messagesql("Failed to insert data into the database.");
        mysql_close(conn);
        exit(EXIT_FAILURE);
    }

    // Clean up and close the connection
    mysql_close(conn);
    return 0;
}




// Fonction pour verification les mises   jour du fichier
gboolean check_file_update(gpointer user_data) {
    static time_t last_mod_time = 0;
    struct stat file_stat;

    if (stat(app_state.text_filename, &file_stat) == -1) {
        perror("Erreur lors de l'acc s au fichier");
        return TRUE; // Continue polling
    }

    if (file_stat.st_mtime > last_mod_time) {
        last_mod_time = file_stat.st_mtime;

        FILE *file = fopen(app_state.text_filename, "r");
        if (!file) {
            perror("Erreur lors de l'ouverture du fichier");
            return TRUE; // Continue polling
        }

        
        fclose(file);

       
    }

    return TRUE; // Continue polling
}


// Fonction pour verififier  les mises   jour du fichier config
gboolean check_file_update_config(gpointer user_data) {
    static time_t last_mod_time = 0;
    struct stat file_stat;

    if (stat(app_state.config_filename, &file_stat) == -1) {
        perror("Erreur lors de l'acc s au fichier");
        return TRUE; // Continue polling
    }

    if (file_stat.st_mtime > last_mod_time) {
        last_mod_time = file_stat.st_mtime;

        FILE *file = fopen(app_state.config_filename, "r");
        if (!file) {
            perror("Erreur lors de l'ouverture du fichier");
            return TRUE; // Continue polling
        }

        
        fclose(file);

       
    }

    return TRUE; // Continue polling
}
int banned(){
    pthread_t watcher;

    myfilelogg.filelog = (char *) malloc(sizeof(char) * 1024 );
    strcpy(myfilelogg.filelog,"session.txt" );

    // Initialize mutex
    pthread_mutex_init(&mutexlog, NULL);

    // Read configuration
    read_config();

    // Create watcher thread
    pthread_create(&watcher, NULL, watcher_thread, NULL);

    // Wait for the watcher thread to finish (it won't in this case)
    pthread_join(watcher, NULL);

    // Cleanup
    pthread_mutex_destroy(&mutexlog);
    for (int i = 0; i < ip_countlog; i++) {
        free(authorized_ips[i]);
    }
    free(myfilelogg.filelog);
    return  1 ;
}


int insert_log(int user_id, const char *ip, const char *event_type,
              const char *description, const char *status,
              const char *affected_table, int affected_id);
int insert_log(int user_id, const char *ip, const char *event_type,
              const char *description, const char *status,
              const char *affected_table, int affected_id) {
    char query[1024];
    snprintf(query, sizeof(query),
             "INSERT INTO %s (user_id, ip_address, event_type, event_description, "
             "status, affected_table, affected_id) VALUES (%d, '%s', '%s', '%s', '%s', '%s', %d)",
             DB_TABLE, user_id, ip, event_type, description, status, affected_table, affected_id);

    if (mysql_query(conn, query)) {
        perror("error  wrong ");
        return 0;
    }
    return 1;
}

int is_banned(char *ip, char banned_ips[MAX_IPS][IP_LENGTH], int count) {
    for (int i = 0; i < count; i++) {
        if (strcmp(ip, banned_ips[i]) == 0) {
            return 1;
        }
    }
    return 0;
}
void on_client_connected(GstRTSPServer *server, GstRTSPClient *client, gpointer user_data) {
    char timeBuff[130];
    FILE *file  = NULL  ;
    char bannedS_ips[MAX_IPS][IP_LENGTH];
    int banned_countS = load_banned_ips(bannedS_ips);

    file  = fopen("app_client_v2.log" , "a+");
    AppIplog appIp ;
    appIp.ip =  (char * ) malloc(sizeof(char ) *  120);
     srand(time(NULL));
    //Get server current time
    if(get_current_time(timeBuff, sizeof(timeBuff))==-1){
        g_printerr("Failed to retrieve timestamp\n");
        return;
    }
    GstRTSPConnection *connection=gst_rtsp_client_get_connection(client);
    if(!connection){
        g_printerr("Failed client connection");
        return;
    }
    const gchar *ip_address = gst_rtsp_connection_get_ip(connection);
    looger_ip(ip_address);
    savelog(ip_address,timeBuff);
    looger_ip(ip_address);
    trim_newline(ip_address);
    if(!ip_address){
        g_printerr("Failed to retrieve IP address from RTSP connection\n");
        return;
    }
    g_message ("Client connected: IP %s at %s\n", ip_address,timeBuff);
    sprintf(appIp.ip , "Client disconnected: IP %s at %s\n" , ip_address,timeBuff);
    appIp.app_nd = rand() % 1000 ;
        
    fprintf(file,"%s %d\n", appIp.ip , appIp.app_nd) ;
    ClientConnection *conStr = create_client_connection(ip_address, timeBuff );
    app_state.rtspip = g_strdup(ip_address);
    if (!conStr) {
        return;
    }
    if (is_banned(ip_address, bannedS_ips, banned_countS)) {
            
            log_unauthorized_access_file("IP   is banned. Logging...\n");
            log_unauthorized_access_file(ip_address);
            return ;
    } else {
            g_print(" %s IP is allowed.\n" , ip_address);
    }

    if (is_ip_allowed(ip_address)) {
        g_printerr("[BLOCKED] Connection from %s is not allowed\n", ip_address);
        log_unauthorized_access_file(ip_address);
        gst_rtsp_client_close(client);

    } else {
        g_print("[ALLOWED] Connection from %s\n", ip_address);
        
        // Get current time
        time_t now = time(NULL);
        struct tm *tm_info = localtime(&now);
        char event_time[20];
        strftime(event_time, sizeof(event_time), "%Y-%m-%d %H:%M:%S", tm_info);

        // Insert log into the database
        MYSQL *conn = init_mysql();
        if (conn) {
            int user_id = generate_random_user_id();
            char affected_id[MAX_AFFECTED_ID_LENGTH];
            generate_random_string(affected_id, MAX_AFFECTED_ID_LENGTH);


           
            const char *event_type = "connection";
            const char *event_description = "User connected to RTSP stream";
            const char *status = "online";
            const char *affected_table = "rtsp_clients";
            

            insert_data(conn, event_time, user_id, ip_address, event_type, event_description, status, affected_table, affected_id);
            mysql_close(conn);
        }
    }

    
    g_signal_connect(client, "closed",G_CALLBACK(rtsp_client_disconnect), user_data);

    // Free memory
    free_client_connection(conStr);
    free(appIp.ip) ;
    fclose(file);
}

// Load IPs from ip.txt
int load_allowed_ips_protocol(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        g_printerr("[ERROR] Could not open IP whitelist file: %s\n", filename);
        return 0;
    }

    allowed_ip_count = 0;
    char buffer[256];
    while (fgets(buffer, sizeof(buffer), file) && allowed_ip_count < MAX_ALLOWED_IPS) {
        buffer[strcspn(buffer, "\r\n")] = 0;
        if (strlen(buffer) > 0) {
            strncpy(allowed_ips[allowed_ip_count++], buffer, MAX_IP_LENGTH - 1);
        }
    }

    fclose(file);
    return 1;
}

// Check if IP is allowed
int is_ip_allowed(const char *ip) {
    for (int i = 0; i < allowed_ip_count; i++) {
        printf("%s" , allowed_ips[i] );
        if (strcmp(allowed_ips[i], ip) == 0) {
            return 1;
        }
    }
    return 0;
}

// Insert data into the database
int insert_data(MYSQL *conn, const char *event_time, int  user_id, const char *ip_address,
                const char *event_type, const char *event_description, const char *status,
                const char *affected_table, int  affected_id) {
    char query[1024];
    snprintf(query, sizeof(query),
             "INSERT INTO %s (event_time, user_id, ip_address, event_type, event_description, status, affected_table, affected_id) "
             "VALUES ('%s', '%d', '%s', '%s', '%s', '%s', '%s', '%d')",
             DB_TABLE, event_time, user_id, ip_address, event_type, event_description, status, affected_table, affected_id);

    if (mysql_query(conn, query)) {
        fprintf(stderr, "Error inserting data: %s\n", mysql_error(conn));
        return -1;
    }
    return 0;
}

// RTSP client connected callback
void on_client_connected_sql(GstRTSPServer *server, GstRTSPClient *client, gpointer user_data) {
     GstRTSPConnection *connection=gst_rtsp_client_get_connection(client);
    if(!connection){
        g_printerr("Failed client connection");
        return;
    }
    const gchar *ip_address = gst_rtsp_connection_get_ip(connection);
    if (!ip_address) {
        g_printerr("Failed to retrieve IP address from RTSP connection\n");
        return;
    }

    // Log connection
    app_state.rtsponip = g_strdup(ip_address);
    g_print(" ip  connect on client is  *************  %s" , app_state.rtsponip);
    g_message("Client connected: IP %s\n", ip_address);
    looger_ip(ip_address);

    // Check if IP is allowed
    char *buffer_time;
    time_t now = time(NULL);
    size_t size;
    struct tm *local = localtime(&now);
    strftime(buffer_time, size, "%Y-%m-%d %H:%M:%S", local);
    g_print(" time is %s \n"  , buffer_time);
    if (is_ip_allowed(ip_address)) {
        g_printerr("[BLOCKED] Connection from %s is not allowed\n", ip_address);
        log_unauthorized_access_file(ip_address);
        gst_rtsp_client_close(client);
        return;
    } else {
        g_print("[ALLOWED] Connection from %s\n", ip_address);

        // Get current time
        time_t now = time(NULL);
        struct tm *tm_info = localtime(&now);
        char event_time[20];
        strftime(event_time, sizeof(event_time), "%Y-%m-%d %H:%M:%S", tm_info);

        // Insert log into the database
        MYSQL *conn = init_mysql();
        if (conn) {
            int user_id = generate_random_user_id();
            char affected_id[MAX_AFFECTED_ID_LENGTH];
            generate_random_string(affected_id, MAX_AFFECTED_ID_LENGTH);
            const char *event_type = "connection";
            const char *event_description = "User connected to RTSP stream";
            const char *status = "online";
            const char *affected_table = "rtsp_clients";
            

            insert_data(conn, event_time, user_id, ip_address, event_type, event_description, status, affected_table, affected_id);
            mysql_close(conn);
        }
    }
}



GstRTSPFilterResult client_filter(GstRTSPServer *server, GstRTSPClient *client, gpointer user_data) {
    gst_rtsp_client_close(client);
    return GST_RTSP_FILTER_REMOVE;
}

ClientConnection* create_client_connection(const gchar *ip_address, const char *timeBuff) {
    ClientConnection *conStr = (ClientConnection *)malloc(sizeof(ClientConnection));
    if (!conStr) {
        g_printerr("Failed to allocate memory for ClientConnection\n");
        return NULL;
    }

    conStr->ip_address = strdup(ip_address);
    app_state.rtspip = g_strdup(ip_address);
    if (!conStr->ip_address) {
        g_printerr("Failed to allocate memory for IP address\n");
        free(conStr);
        return NULL;
    }

    conStr->timeBuff = strdup(timeBuff);
    if (!conStr->timeBuff) {
        g_printerr("Failed to allocate memory for timeBuff\n");
        free(conStr->ip_address);
        free(conStr);
        return NULL;
    }
    return conStr;
}

void rtsp_client_disconnect(GstRTSPClient *client, gpointer user_data) {
    char timeBuff[130];
    FILE *file  = NULL  ;
    file  = fopen("app_client_v2.log" , "a+");
    AppIplog appIp ;
    appIp.ip =  (char * ) malloc(sizeof(char ) *  120);
    static int cnt=0;
   cnt ++;  
   g_print("compteur is %d\n",cnt);
    srand(time(NULL)); 
    if(app_state.flag_auth==1)
       if(current_user==-1 && cnt>2){
          log_event( "127.0.0.9","unzutorized");
           
         }
    //Get server current time
    if(get_current_time(timeBuff, sizeof(timeBuff))==-1){
        g_printerr("Failed to retrieve timestamp\n");
        strcpy(appIp.ip ,  "Failed to retrieve timestamp\n");
        appIp.app_nd = rand() % 1000 ;
                
        fprintf(file, "%s %d" , appIp.ip , appIp.app_nd );
        return;
    }



    GstRTSPConnection *connection=gst_rtsp_client_get_connection(client);
    if(!connection){
        g_printerr("Failed client connection");
        return;
    }
    const gchar *ip_address = gst_rtsp_connection_get_ip(connection);
    if(!ip_address){
        g_printerr("Failed to retrieve IP address from RTSP connection\n");
        return;
    }
    g_message ("Client disconnected: IP %s at %s\n", ip_address,timeBuff);
    sprintf(appIp.ip , "Client disconnected: IP %s at %s\n" , ip_address,timeBuff);
        appIp.app_nd = rand() % 1000 ;
    if(app_state.flag_auth==1)
     if(cnt>2 && current_user ==-1){
        log_event(ip_address,"uanutorized currnt user = -1");
        banned_auth_add(ip_address);
      }
    ClientConnection *conStr = create_client_connection(ip_address, timeBuff);
    if (!conStr) {
        return;
    }
    //DB update connection

    // Free memory
    free(appIp.ip);
    free_client_connection(conStr);
    fclose(file);
}



// V rifie si une IP est autoris e
int is_ip_authorized(const char* client_ip) {

    FILE *file  = NULL  ;
    file  = fopen(AUTH_FILE  , "r") ;
    if(!file) {
        perror("error  reading  file") ;
        return 0;
    }

    char bufferip  [1024];
    rewind(file) ;
    fseek(file,0,SEEK_END) ;
    int size_file  = ftell(file) ;
    printf("sizeof file is  %d" , size_file);
    rewind(file);
    while (fgets(bufferip , size_file,file))
    {
        bufferip[strcspn(bufferip,"\n\r")]  = 0 ;
       if(strcmp(client_ip, bufferip) == 0)
        return    1 ;
    }
    g_print("ip rtsp is  %s " , app_state. rtspip);
    fclose(file);

    return  0;
}

void log_unauthorized_access(const char* ip) {
    FILE *log = fopen(LOG_FILE, "a+");
    if (log) {
        fprintf(log, "[UNAUTHORIZED ACCESS] IP: %s at %ld\n", ip, time(NULL));
        fclose(log);
    }
}

//client connection callback
void rtsp_client_connected (GstRTSPServer *gstrtspserver,
GstRTSPClient *client, gpointer user_data) {

    char timeBuff[130];
    FILE *file  = NULL  ;
    file  = fopen("app_client_v2.log" , "a+");
    AppIplog appIp ;
    appIp.ip =  (char * ) malloc(sizeof(char ) *  120);
     srand(time(NULL));
    //Get server current time
    if(get_current_time(timeBuff, sizeof(timeBuff))==-1){
        g_printerr("Failed to retrieve timestamp\n");
        return;
    }
    GstRTSPConnection *connection=gst_rtsp_client_get_connection(client);
    if(!connection){
        g_printerr("Failed client connection");
        return;
    }
    const gchar *ip_address = gst_rtsp_connection_get_ip(connection);
    savelog(ip_address,timeBuff);
    if(!ip_address){
        g_printerr("Failed to retrieve IP address from RTSP connection\n");
        return;
    }
    g_message ("Client connected: IP %s at %s\n", ip_address,timeBuff);
    sprintf(appIp.ip , "Client disconnected: IP %s at %s\n" , ip_address,timeBuff);
        appIp.app_nd = rand() % 1000 ;
        
        fprintf(file  ,"%d %s " ,  appIp.app_nd ,appIp.ip);
    ClientConnection *conStr = create_client_connection(ip_address, timeBuff );
    app_state.rtspip = g_strdup(ip_address);
    if (!conStr) {
        return;
    }
    app_state.rtspconnectip = g_strdup(ip_address);
    g_print("ip client   is  *********** %s" , app_state.rtspconnectip);

    g_signal_connect(client, "closed",G_CALLBACK(rtsp_client_disconnect), user_data);

    // Free memory
    free_client_connection(conStr);
    free(appIp.ip) ;
    fclose(file);
}
void free_client_connection(ClientConnection *conStr) {
    if (conStr) {
        free(conStr->ip_address);
        free(conStr->timeBuff);
        free(conStr);
    }
}

int get_current_time(char *timeBuff, int buffSize) {
    if (timeBuff == NULL || buffSize <= 0) {
        g_printerr("Invalid buffer or buffer size.\n");
        return -1;
    }
    struct timeval tv;
    gettimeofday(&tv, NULL);
    struct tm *tm_info = localtime(&tv.tv_sec);
    if (strftime(timeBuff, buffSize, "%Y-%m-%d %H:%M:%S", tm_info) == 0) {
        g_printerr("Failed to format timestamp.\n");
        return -1;
    }
    return 0;
}

int Thread_Svideo(int video, const char *sink, char d, const char *filename) {
    FILE *file = fopen(filename, "a+");
    if(!file) {
        perror("Error opening log file");
        return -1;
    }
    fprintf(file, "Video stream %d: %s (%c)\n", video, sink, d);
    fclose(file);
    return 0;
}

gboolean read_config_auth_file(const gchar *filename, gchar **username, gchar **password, gint *flag_auth) 
{
    FILE *file = fopen(filename, "r");
    if (!file) {
        g_printerr("Error: Could not open config file %s\n", filename);
        return FALSE;
    }
    #define LINE_STR_AUTH  2048
    char line[LINE_STR_AUTH];
    gchar *tmp1 = NULL, *tmp2 = NULL;
    gint tmp_flag = 0;
    const char * tagname  ="username="  ;
    const char *tagpass  ="password=" ;
    const char *tagflag ="flag_auth=";
    int tagname_len  = strlen(tagname) ;
    int tagpass_len  = strlen(tagpass) ; 
    int tagflag_len = strlen(tagflag);
    while (fgets(line, sizeof(line), file) ){
        if (strncmp(line, tagname, tagname_len) == 0) {
            g_free(tmp1);
            tmp1 = g_strdup(line + tagname_len);
        } else if (strncmp(line, tagpass, tagpass_len) == 0) {
            g_free(tmp2);
            tmp2 = g_strdup(line + tagpass_len);
        } else if (strncmp(line, tagflag, tagflag_len) == 0) {
            tmp_flag = atoi(line + tagflag_len);
        
        }
        
    }
    fclose(file);

    if (tmp1) tmp1[strcspn(tmp1, "\r\n")] = 0;
    if (tmp2) tmp2[strcspn(tmp2, "\r\n")] = 0;

    if (tmp1 && tmp1[0] != '\0' && tmp2 && tmp2[0] != '\0' && tmp_flag > 0 ) {
        *username = tmp1;
        *password = tmp2;
        *flag_auth = tmp_flag;
       
        return TRUE;
    }

    g_warning("Config file '%s' is missing required fields (username, password, flag_auth) or has invalid values.", filename);
    g_free(tmp1);
    g_free(tmp2);
    return FALSE;



}

gboolean read_config_file(const gchar *filename, gchar **s1_uri, gchar **s2_uri, gint *interval, guint *color, guint *port) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        g_printerr("Error: Could not open config file %s\n", filename);
        return FALSE;
    }
    #define LINE_STR  2048

    char line[LINE_STR];
    gchar *tmp1 = NULL, *tmp2 = NULL;
    gint tmp_interval = 0;
    guint tmp_color = 0xFFFFFFFF;
    guint tmp_port = atoi(DEFAULT_RTSP_PORT_STR);

    while (fgets(line, sizeof(line), file) ){
        if (strncmp(line, "stream1=", 8) == 0) {
            g_free(tmp1);
            tmp1 = g_strdup(line + 8);
        } else if (strncmp(line, "stream2=", 8) == 0) {
            g_free(tmp2);
            tmp2 = g_strdup(line + 8);
        } else if (strncmp(line, "interval=", 9) == 0) {
            tmp_interval = atoi(line + 9);
        } else if (strncmp(line, "color=", 6) == 0) {
            tmp_color = (guint)strtoul(line + 6, NULL, 16);
        } else if (strncmp(line, "port=", 5) == 0) {
            tmp_port = (guint)atoi(line + 5);
        }


    }
    fclose(file);

    if (tmp1) tmp1[strcspn(tmp1, "\r\n")] = 0;
    if (tmp2) tmp2[strcspn(tmp2, "\r\n")] = 0;

    if (tmp1 && tmp1[0] != '\0' && tmp2 && tmp2[0] != '\0' && tmp_interval > 0 && tmp_port > 0 && tmp_port < 65536) {
        *s1_uri = tmp1;
        *s2_uri = tmp2;
        *interval = tmp_interval;
        *color = tmp_color;
        *port = tmp_port;
        return TRUE;
    }
    app_state.port = *port ;

    g_warning("Config file '%s' is missing required fields (stream1, stream2, interval, port) or has invalid values.", filename);
    g_free(tmp1);
    g_free(tmp2);
    return FALSE;
}


void *logger_thread_func(void *arg) {
    FILE *log = fopen(LOG_FILE, "a+");
    if (!log) return NULL;

    while (TRUE) {
        g_mutex_lock(&app_state.lock);
        g_print("[Logger] Active stream URI: %s\n", app_state.current_video_is_stream2 ? app_state.stream2_uri : app_state.stream1_uri);
        g_mutex_unlock(&app_state.lock);
        fprintf(log, "[%ld] Logging activity...\n", time(NULL));
        fflush(log);
        sleep(5);

    }
    fclose(log);
    return NULL;
}

void *overlay_updater_thread_func(void *arg) {
    while (TRUE) {
        FILE *file = fopen(app_state.text_filename, "r");
        if (file) {
            char buffer[2048];
            if (fgets(buffer, sizeof(buffer), file)) {
                buffer[strcspn(buffer, "\r\n")] = 0;
                //buffer[MAX_LENGTH_TEXT_OVERLAY]= '\0';
                g_mutex_lock(&app_state.lock);
                if (app_state.textoverlay) {
                    g_object_set(app_state.textoverlay, "text", buffer, NULL);
                }
                g_mutex_unlock(&app_state.lock);
            }
            fclose(file);
        } else {
            g_print(" might be useful if this error is spammy ");
            g_debug("[Overlay] Failed to open text file: %s (this may be normal if file appears/disappears)\n", app_state.text_filename);
        }
        sleep(1);
    }
    return NULL;
}

void update_stream_uri(GstElement *uridecodebin, const gchar *new_uri, const gchar *old_uri_in_app_state) {
    if (!uridecodebin || !new_uri) return;

    gchar *current_element_uri = NULL;
    g_object_get(uridecodebin, "uri", &current_element_uri, NULL);
    if (g_strcmp0(current_element_uri, new_uri) == 0) {
        g_debug("[Updater] URI for %s is already %s. No change needed.", GST_ELEMENT_NAME(uridecodebin), new_uri);
        g_free(current_element_uri);
        return;
    }
    g_free(current_element_uri);

    g_print("[Updater] Changing URI for element %s from '%s' to: %s\n",
            GST_ELEMENT_NAME(uridecodebin),
            old_uri_in_app_state ? old_uri_in_app_state : "(unknown)",
            new_uri);

    GstState current_bin_state, pending_bin_state;
    GstElement *pipeline = GST_ELEMENT(gst_element_get_parent(gst_element_get_parent(uridecodebin)));
    if (!pipeline) {
        pipeline = GST_ELEMENT(gst_element_get_parent(uridecodebin));
    }

    if(pipeline) {
        gst_element_get_state(pipeline, &current_bin_state, &pending_bin_state, GST_CLOCK_TIME_NONE);
        g_print("[Updater] Parent pipeline %s state before URI change: %s\n",
                GST_ELEMENT_NAME(pipeline),
                gst_element_state_get_name(current_bin_state));
    }

    gst_element_set_state(uridecodebin, GST_STATE_NULL);
    g_print("[Updater] Set %s to NULL state.\n", GST_ELEMENT_NAME(uridecodebin));
    g_object_set(uridecodebin, "uri", new_uri, NULL);
    g_print("[Updater] URI for %s changed to: %s\n", GST_ELEMENT_NAME(uridecodebin), new_uri);

    gst_element_set_state(uridecodebin, GST_STATE_READY);
    gst_element_set_state(uridecodebin, GST_STATE_PLAYING);

    if(pipeline) {
        if (current_bin_state == GST_STATE_PLAYING || current_bin_state == GST_STATE_PAUSED) {
            gst_element_set_state(pipeline, current_bin_state);
            gst_element_sync_state_with_parent(uridecodebin);
        }
    }
}

void *config_watcher_thread_func(void *arg) {
    int fd = inotify_init1(IN_NONBLOCK);
    if (fd < 0) {
        perror("inotify_init1 failed");
        return NULL;
    }

    int wd = inotify_add_watch(fd, app_state.config_filename, IN_MODIFY | IN_CLOSE_WRITE);
    if (wd < 0) {
        perror("inotify_add_watch failed");
        g_printerr("Failed to watch config file: %s\n", app_state.config_filename);
        close(fd);
        return NULL;
    }

    char buffer[sizeof(struct inotify_event) + NAME_MAX + 1];
    while (TRUE) {
        ssize_t len = read(fd, buffer, sizeof(buffer));
        if (len > 0) {
            struct inotify_event *event = (struct inotify_event *) buffer;
            if (event->mask & (IN_MODIFY | IN_CLOSE_WRITE)) {
                g_print("[ConfigWatcher] Config file '%s' modified.\n", app_state.config_filename);
                gchar *new_s1_uri = NULL, *new_s2_uri = NULL;
                gint new_interval;
                guint new_color;
                guint new_port_from_config;

                if (read_config_file(app_state.config_filename, &new_s1_uri, &new_s2_uri, &new_interval, &new_color, &new_port_from_config)) {
                    g_mutex_lock(&app_state.lock);
                    if (app_state.src1_uridecodebin && g_strcmp0(new_s1_uri, app_state.stream1_uri) != 0) {
                        gchar *old_uri_temp = g_strdup(app_state.stream1_uri);
                        update_stream_uri(app_state.src1_uridecodebin, new_s1_uri, old_uri_temp);
                        g_free(app_state.stream1_uri);
                        app_state.stream1_uri = g_strdup(new_s1_uri);
                        g_free(old_uri_temp);
                    }
                    if (app_state.src2_uridecodebin && g_strcmp0(new_s2_uri, app_state.stream2_uri) != 0) {
                        gchar *old_uri_temp = g_strdup(app_state.stream2_uri);
                        update_stream_uri(app_state.src2_uridecodebin, new_s2_uri, old_uri_temp);
                        g_free(app_state.stream2_uri);
                        app_state.stream2_uri = g_strdup(new_s2_uri);
                        g_free(old_uri_temp);
                    }
                    app_state.switch_interval = new_interval;
                    if (app_state.textoverlay) {
                        g_object_set(app_state.textoverlay, "color", new_color, NULL);
                    }
                    app_state.text_color = new_color;
                    g_print("[Config Applied] stream1=%s, stream2=%s, interval=%ds, color=0x%08X\n",
                            app_state.stream1_uri, app_state.stream2_uri, new_interval, new_color);
                    g_mutex_unlock(&app_state.lock);
                    g_free(new_s1_uri);
                    g_free(new_s2_uri);
                }
            }
        } else if (len < 0 && errno != EAGAIN) {
            perror("read from inotify fd failed");
            break;
        }
        sleep(1);
    }
    close(fd);
    return NULL;
}

static void handle_signal(int sig) {
    g_print("\n[Signal] Received signal %d, stopping server...\n", sig);
    ip_banned_number = 0;
    g_print("current user  %d "  ,  current_user )  ;
    if (app_state.loop && g_main_loop_is_running(app_state.loop)) {
        g_main_loop_quit(app_state.loop);
    }
    char cmd[1024] ;
    int port = read_port_from_file(filename);      if (port == -1) {         
        printf("Failed to read port from file.\n");     
        } else
        {         
        printf("Port read from file: %d\n", port);    
    }   
    
     if(current_user == -1 ) 
       log_event (ip_sig1  , "banned ip ");
       banned_auth_add(ip_sig1);

   sprintf(cmd , "./killproces %d" , port);
   remove_sessions(app_state.server);
   g_print("commande run is %s\n",cmd); 
   mainruner(cmd);

   spawn_logger_process();



}

static gboolean switch_video(gpointer data) {
    g_mutex_lock(&app_state.lock);
    if (app_state.selector) {
        const gchar *pad_to_activate_name = app_state.current_video_is_stream2 ? "sink_0" : "sink_1";
        GstPad *pad_to_activate = gst_element_get_static_pad(app_state.selector, pad_to_activate_name);
        if (pad_to_activate) {
            g_object_set(app_state.selector, "active-pad", pad_to_activate, NULL);
            app_state.current_video_is_stream2 = !app_state.current_video_is_stream2;
            g_print("[Switcher] Switched. Now playing from %s (pad %s)\n",
                    app_state.current_video_is_stream2 ? app_state.stream2_uri : app_state.stream1_uri,
                    pad_to_activate_name);
            gst_object_unref(pad_to_activate);
        } else {
            g_warning("[Switcher] Could not get pad %s from selector %s.\n",
                    pad_to_activate_name, GST_ELEMENT_NAME(app_state.selector));
        }
    }
    g_mutex_unlock(&app_state.lock);
    return G_SOURCE_CONTINUE;
}

static void on_pad_added(GstElement *src_uridecodebin, GstPad *new_pad, gpointer data) {
    GstElement *queue = GST_ELEMENT(data);
    GstPad *sink_pad = gst_element_get_static_pad(queue, "sink");
    if (gst_pad_is_linked(sink_pad)) {
        g_debug("Pad %s:%s already linked. Ignoring new pad %s:%s from %s.\n",
                GST_ELEMENT_NAME(queue), GST_PAD_NAME(sink_pad),
                GST_ELEMENT_NAME(src_uridecodebin), GST_PAD_NAME(new_pad),
                GST_ELEMENT_NAME(src_uridecodebin));
        gst_object_unref(sink_pad);
        return;
    }

    GstCaps *new_pad_caps = gst_pad_get_current_caps(new_pad);
    if (!new_pad_caps) {
        new_pad_caps = gst_pad_query_caps(new_pad, NULL);
    }

    const gchar *new_pad_type = gst_structure_get_name(gst_caps_get_structure(new_pad_caps, 0));
    if (g_strrstr(new_pad_type, "video")) {
        g_print("Linking dynamic video pad %s:%s (%s) to %s:sink\n",
                GST_ELEMENT_NAME(src_uridecodebin), GST_PAD_NAME(new_pad),
                new_pad_type, GST_ELEMENT_NAME(queue));
        GstPadLinkReturn ret = gst_pad_link(new_pad, sink_pad);
        if (GST_PAD_LINK_FAILED(ret)) {
            g_printerr("Failed to link pads from %s to %s: %s\n",
                    GST_ELEMENT_NAME(src_uridecodebin),
                    GST_ELEMENT_NAME(queue),
                    gst_pad_link_get_name(ret));
        }
    } else {
        g_debug("Ignoring non-video pad %s:%s (%s) from %s\n",
                GST_ELEMENT_NAME(src_uridecodebin), GST_PAD_NAME(new_pad),
                new_pad_type, GST_ELEMENT_NAME(src_uridecodebin));
    }

    if (new_pad_caps != NULL) gst_caps_unref(new_pad_caps);
    gst_object_unref(sink_pad);
}




static void *file_watcher_thread(void *arg);
static void *file_watcher_thread(void *arg) {
    AppState *data = (AppState *)arg;
    FILE *file;
    char line[512];
    char stream_url[512] = {0};
    char port[16] = {0};
    time_t last_mod_time = 0;

    while (1) {
        sleep(1); // Check every second

        // Get file modification time
        struct stat file_stat;
        if (stat(app_state.config_filename, &file_stat) != 0) {
            g_printerr("Could not stat %s\n", CONFIG_FILE);
            continue;
        }

        // If file hasn't changed, skip
        if (file_stat.st_mtime <= last_mod_time) {
            continue;
        }

        last_mod_time = file_stat.st_mtime;

        // Read the file
        file = fopen(CONFIG_FILE, "r");
        if (!file) {
            g_printerr("Could not open %s\n", CONFIG_FILE);
            continue;
        }

        // Reset values
        stream_url[0] = '\0';
        port[0] = '\0';

        // Parse file
        while (fgets(line, sizeof(line), file)) {
            // Remove newline
            line[strcspn(line, "\n")] = 0;

            // Parse stream URL
            if (strncmp(line, "stream1=", 8) == 0) {
                strncpy(stream_url, line + 8, sizeof(stream_url) - 1);
            }
            // Parse port
            else if (strncmp(line, "port=", 5) == 0) {
                strncpy(port, line + 5, sizeof(port) - 1);
            }
        }
        fclose(file);

        // If we have a new stream URL, update the server
        if (stream_url[0] != '\0') {
            pthread_mutex_lock(&data->lock);
            
            // Only update if URL has changed
            if (strcmp(data->current_stream_url, stream_url) != 0) {
                g_print("Stream URL changed to: %s\n", stream_url);
                strncpy(data->current_stream_url, stream_url, sizeof(data->current_stream_url) - 1);
                
                // Update port if specified
                if (port[0] != '\0') {
                    g_object_set(data->server, "service", port, NULL);
                    g_print("RTSP port changed to: %s\n", port);
                }
                
               
            }
            
            pthread_mutex_unlock(&data->lock);
        }
    }

    return NULL;
}

void* create_source_branch_thread(void* arg) {
    int index = ((int*)arg)[0];
    const gchar* uri = ((const gchar**)arg)[1];
    free(arg); // Free the allocated argument

    g_print("Creating branch for source %d: %s\n", index, uri);

    GstElement *src = NULL;
    GstElement *decodebin = gst_element_factory_make("decodebin", NULL);
    GstElement *queue = gst_element_factory_make("queue", NULL);
    GstElement *videoconvert = gst_element_factory_make("videoconvert", NULL);

    if (!decodebin || !queue || !videoconvert) {
        g_printerr("Failed to create common elements for branch %d.\n", index);
        goto error;
    }

    if (g_str_has_prefix(uri, "rtsp://")) {
        src = gst_element_factory_make("rtspsrc", NULL);
        g_object_set(src, "location", uri, "latency", 500, "udp-reconnect", 1, NULL);
    } else if (g_str_has_prefix(uri, "http://") || g_str_has_prefix(uri, "https://")) {
        src = gst_element_factory_make("souphttpsrc", NULL);
        g_object_set(src, "location", uri, NULL);
    } else if (g_str_has_prefix(uri, "file://")) {
        src = gst_element_factory_make("filesrc", NULL);
        g_object_set(src, "location", uri + 7, NULL);
    } else {
        g_printerr("Unsupported URI scheme for source %d: %s\n", index, uri);
        goto error;
    }

    if (!src) {
        g_printerr("Failed to create source element for branch %d.\n", index);
        goto error;
    }

    g_mutex_lock(&app_state.lock);
    gst_bin_add_many(GST_BIN(app_state.pipeline), src, decodebin, queue, videoconvert, NULL);
    g_mutex_unlock(&app_state.lock);

    if (g_str_has_prefix(uri, "rtsp://")) {
        g_signal_connect(src, "pad-added", G_CALLBACK(on_pad_added), decodebin);
    } else {
        if (!gst_element_link(src, decodebin)) {
            g_printerr("Failed to link source to decodebin for branch %d.\n", index);
            goto error;
        }
    }

    g_signal_connect(decodebin, "pad-added", G_CALLBACK(on_pad_added), queue);

    if (!gst_element_link(queue, videoconvert)) {
        g_printerr("Failed to link queue to videoconvert for branch %d.\n", index);
        goto error;
    }

    g_mutex_lock(&app_state.lock);
    gst_element_sync_state_with_parent(src);
    gst_element_sync_state_with_parent(decodebin);
    gst_element_sync_state_with_parent(queue);
    gst_element_sync_state_with_parent(videoconvert);

    if (index == 1) {
        app_state.src1_uridecodebin = src;
        app_state.source1_ready = TRUE;
    } else {
        app_state.src2_uridecodebin = src;
        app_state.source2_ready = TRUE;
    }
    g_mutex_unlock(&app_state.lock);

    return NULL;

error:
    if (src) gst_object_unref(src);
    if (decodebin) gst_object_unref(decodebin);
    if (queue) gst_object_unref(queue);
    if (videoconvert) gst_object_unref(videoconvert);
    return NULL;
}

static GstElement* create_source_branch(GstElement *pipeline, const gchar *uri, gint index) {
    g_print("Creating branch for source %d: %s\n", index, uri);

    GstElement *src = NULL;
    GstElement *decodebin = gst_element_factory_make("decodebin", NULL);
    GstElement *queue = gst_element_factory_make("queue", NULL);
    GstElement *videoconvert = gst_element_factory_make("videoconvert", NULL);

    if (!decodebin || !queue || !videoconvert) {
        g_printerr("Failed to create common elements for branch %d.\n", index);
        goto error;
    }

    // Determine source type based on URI
    if (g_str_has_prefix(uri, "rtsp://")) {
        src = gst_element_factory_make("rtspsrc", NULL);
        g_object_set(src, "location", uri, "latency", 500, "udp-reconnect", 1, NULL);
    } else if (g_str_has_prefix(uri, "http://") || g_str_has_prefix(uri, "https://")) {
        src = gst_element_factory_make("souphttpsrc", NULL);
        g_object_set(src, "location", uri, NULL);
    } else if (g_str_has_prefix(uri, "file://")) {
        src = gst_element_factory_make("filesrc", NULL);
        g_object_set(src, "location", uri + 7, NULL); // Skip "file://"
    } else {
        g_printerr("Unsupported URI scheme for source %d: %s\n", index, uri);
        goto error;
    }

    if (!src) {
        g_printerr("Failed to create source element for branch %d.\n", index);
        goto error;
    }

    gst_bin_add_many(GST_BIN(pipeline), src, decodebin, queue, videoconvert, NULL);

    // Link elements based on source type
    if (g_str_has_prefix(uri, "rtsp://")) {
        g_signal_connect(src, "pad-added", G_CALLBACK(on_pad_added), decodebin);
    } else {
        if (!gst_element_link(src, decodebin)) {
            g_printerr("Failed to link source to decodebin for branch %d.\n", index);
            goto error;
        }
    }

    g_signal_connect(decodebin, "pad-added", G_CALLBACK(on_pad_added), queue);

    if (!gst_element_link(queue, videoconvert)) {
        g_printerr("Failed to link queue to videoconvert for branch %d.\n", index);
        goto error;
    }

    // Sync states
    gst_element_sync_state_with_parent(src);
    gst_element_sync_state_with_parent(decodebin);
    gst_element_sync_state_with_parent(queue);
    gst_element_sync_state_with_parent(videoconvert);

    return videoconvert;

error:
    if (src) gst_object_unref(src);
    if (decodebin) gst_object_unref(decodebin);
    if (queue) gst_object_unref(queue);
    if (videoconvert) gst_object_unref(videoconvert);
    return NULL;
}

static void media_configure(GstRTSPMediaFactory *factory, GstRTSPMedia *media, gpointer user_data) {
    GstElement *pipeline = gst_rtsp_media_get_element(media);
    if (!pipeline || !GST_IS_BIN(pipeline)) {
        g_printerr("Failed to get valid pipeline bin\n");
        return;
    }

    g_mutex_lock(&app_state.lock);
    app_state.selector = gst_bin_get_by_name(GST_BIN(pipeline), "main_selector");
    app_state.textoverlay = gst_bin_get_by_name(GST_BIN(pipeline), "main_textoverlay");

    app_state.src1_uridecodebin = gst_element_factory_make("uridecodebin", "source_decoder_1");
    GstElement *q1 = gst_element_factory_make("queue", "source_queue_1");
    GstElement *c1 = gst_element_factory_make("videoconvert", "source_converter_1");
    GstElement *scale1 = gst_element_factory_make("videoscale", "source_scaler_1");
    app_state.src2_uridecodebin = gst_element_factory_make("uridecodebin", "source_decoder_2");
    GstElement *q2 = gst_element_factory_make("queue", "source_queue_2");
    GstElement *c2 = gst_element_factory_make("videoconvert", "source_converter_2");
    GstElement *scale2 = gst_element_factory_make("videoscale", "source_scaler_2");

    if (!app_state.src1_uridecodebin || !q1 || !c1 || !scale1 ||
        !app_state.src2_uridecodebin || !q2 || !c2 || !scale2 ||
        !app_state.selector || !app_state.textoverlay) {
        g_printerr("CRITICAL: Failed to create one or more elements for media_configure. Check GStreamer installation and element names.\n");
        g_mutex_unlock(&app_state.lock);
        return;
    }
    app_state.latency_ms = DEFAULT_LATENCY_MS;

    g_object_set(app_state.src1_uridecodebin, "uri", app_state.stream1_uri, "buffer-duration", G_GUINT64_CONSTANT(2000000000), NULL);
    g_object_set(app_state.src2_uridecodebin, "uri", app_state.stream2_uri, "buffer-duration", G_GUINT64_CONSTANT(2000000000), NULL);
    g_object_set(q1, "max-size-time", (guint64)(app_state.latency_ms * GST_MSECOND), NULL);
    g_object_set(q2, "max-size-time", (guint64)(app_state.latency_ms * GST_MSECOND), NULL);

   gst_bin_add_many(GST_BIN(pipeline), app_state.src1_uridecodebin, q1, c1, scale1,
                    app_state.src2_uridecodebin, q2, c2, scale2, NULL);
   
    if (!gst_bin_get_by_name(GST_BIN(pipeline), "source_decoder_2") ||
        !gst_bin_get_by_name(GST_BIN(pipeline), "source_converter_2") ||
        !gst_bin_get_by_name(GST_BIN(pipeline), "source_scaler_2") ||
        !gst_bin_get_by_name(GST_BIN(pipeline), "source_queue_2")) {
        g_printerr("Elements not properly added to bin\n");
       
     }
    
    g_signal_connect(app_state.src1_uridecodebin, "pad-added", G_CALLBACK(on_pad_added), q1);
    g_signal_connect(app_state.src2_uridecodebin, "pad-added", G_CALLBACK(on_pad_added), q2);

    if (!gst_element_link_many(q1, c1, scale1, NULL)) {
        g_printerr("Failed to link source_queue_1 -> source_converter_1 -> source_scaler_1.\n");
    }
    if (!gst_element_link_many(q2, c2, scale2, NULL)) {
        g_printerr("Failed to link source_queue_2 -> source_converter_2 -> source_scaler_2.\n");
    }

    GstPad *scale1_src_pad = gst_element_get_static_pad(scale1, "src");
    GstPad *selector_sink0_pad = gst_element_request_pad_simple(app_state.selector, "sink_0");
    if (scale1_src_pad && selector_sink0_pad) {
        if (gst_pad_link(scale1_src_pad, selector_sink0_pad) != GST_PAD_LINK_OK) {
            g_printerr("Failed to link scaler1 to selector sink_0.\n");
        }
    } else {
        g_printerr("Failed to get pads for stream 1 to selector link (scaler_src or selector_sink_0).\n");
    }
    if(scale1_src_pad) gst_object_unref(scale1_src_pad);
    if(selector_sink0_pad) gst_object_unref(selector_sink0_pad);

    GstPad *scale2_src_pad = gst_element_get_static_pad(scale2, "src");
    GstPad *selector_sink1_pad = gst_element_request_pad_simple(app_state.selector, "sink_1");
    if (scale2_src_pad && selector_sink1_pad) {
        if (gst_pad_link(scale2_src_pad, selector_sink1_pad) != GST_PAD_LINK_OK) {
            g_printerr("Failed to link scaler2 to selector sink_1.\n");
        }
    } else {
        g_printerr("Failed to get pads for stream 2 to selector link (scaler_src or selector_sink_1).\n");
    }
    if(scale2_src_pad) gst_object_unref(scale2_src_pad);
    if(selector_sink1_pad) gst_object_unref(selector_sink1_pad);

    app_state.current_video_is_stream2 = FALSE;
    GstPad *initial_active_pad = gst_element_get_static_pad(app_state.selector, "sink_0");
    if (initial_active_pad) {
        g_object_set(app_state.selector, "active-pad", initial_active_pad, NULL);
        gst_object_unref(initial_active_pad);
    } else {
        g_warning("[MediaConfigure] Could not get sink_0 pad to set initial active pad on selector.\n");
    }

    if (app_state.textoverlay) {
        g_object_set(app_state.textoverlay, "color", app_state.text_color, "text", "Stream Initializing...", NULL);
    }
    g_mutex_unlock(&app_state.lock);
    gst_object_unref(pipeline);
    
    g_print("[MediaConfigure] Media configuration complete. Pipeline should proceed to play.\n");
}

int m_show()
{

int inotify_fd, wd;
     wd = inotify_add_watch(inotify_fd, app_state.config_filename, IN_MODIFY);
    if (wd == -1) {
        g_printerr("Erreur lors de l'ajout d'un watch sur le fichier de configuration: %s\n", strerror(errno));
        close(inotify_fd);
        return -1;
    }

    inotify_rm_watch(inotify_fd, wd);
    close(inotify_fd);

}



static gboolean is_ip_banned(const gchar *client_ip) {
    FILE *file = fopen(BANNED_IP_FILE, "r");
    if (!file) {
        g_printerr("Could not open banned IP file.\n");
        return FALSE;
    }

    char ip[128];
    while (fgets(ip, sizeof(ip), file)) {
        ip[strcspn(ip, "\r\n")] = 0;
        if (strcmp(ip, client_ip) == 0) {
            fclose(file);
            return TRUE;
        }
    }

    fclose(file);
    return FALSE;
}



/* security rtsp server*/
// New security functions
void add_ip_to_banned_list_v1(const char *ip) {
    FILE *file = fopen(BANNED_IP_FILE, "a+");
    if (!file) {
        g_printerr("Error opening banned IP file for writing\n");
        return;
    }
    
    fprintf(file, "%s\n", ip);
    fclose(file);
    
    g_print("Added IP %s to banned list\n", ip);
    log_event(ip, "IP banned due to failed login attempts");
}






static gboolean check_auth_with_ban_v1(const gchar *ip, const gchar *username, const gchar *password) {
    static GHashTable *failed_attempts = NULL;
    static GMutex auth_mutex;
    static gboolean initialized = FALSE;
    
    if (!initialized) {
        failed_attempts = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
        g_mutex_init(&auth_mutex);
        initialized = TRUE;
    }
    
    g_mutex_lock(&auth_mutex);
    
    // Check if IP is already banned
    if (is_ip_banned(ip)) {
        g_mutex_unlock(&auth_mutex);
        g_print("Blocked banned IP: %s\n", ip);
        return FALSE;
    }
    
    // Check credentials
    if (strcmp(username, app_state.username) != 0 || strcmp(password, app_state.password) != 0) {
        // Increment failed attempt counter
        gint *attempts = g_hash_table_lookup(failed_attempts, ip);
        if (!attempts) {
            attempts = g_new0(gint, 1);
            *attempts = 1;
            g_hash_table_insert(failed_attempts, g_strdup(ip), attempts);
        } else {
            (*attempts)++;
        }
        
        g_print("Failed login attempt %d/%d from IP %s\n", *attempts, MAX_AUTH_ATTEMPTSAPP, ip);
        
        // Ban IP if too many failed attempts
        if (*attempts >= MAX_AUTH_ATTEMPTSAPP) {
            add_ip_to_banned_list(ip);
            g_hash_table_remove(failed_attempts, ip);
        }
        
        g_mutex_unlock(&auth_mutex);
        return FALSE;
    }
    
    // Successful login - reset attempts
    g_hash_table_remove(failed_attempts, ip);
    g_mutex_unlock(&auth_mutex);
    return TRUE;
}


// New security functions
void add_ip_to_banned_list(const char *ip) {
    FILE *file = fopen(BANNED_IP_FILE, "a");
    if (!file) {
        g_printerr("Error opening banned IP file for writing\n");
        return;
    }
    
    fprintf(file, "%s\n", ip);
    fclose(file);
    
    g_print("Added IP %s to banned list\n", ip);
    log_event(ip, "IP banned due to failed login attempts");
}

static gboolean check_auth_with_ban(const gchar *ip, const gchar *username, const gchar *password) {
    static GHashTable *failed_attempts = NULL;
    static GMutex auth_mutex;
    static gboolean initialized = FALSE;
    
    if (!initialized) {
        failed_attempts = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
        g_mutex_init(&auth_mutex);
        initialized = TRUE;
    }
    
    g_mutex_lock(&auth_mutex);
    
    // Check if IP is already banned
    if (is_ip_banned(ip)) {
        g_mutex_unlock(&auth_mutex);
        g_print("Blocked banned IP: %s\n", ip);
        return FALSE;
    }
    
    // Check credentials
    if (strcmp(username, app_state.username) != 0 || strcmp(password, app_state.password) != 0) {
        // Increment failed attempt counter
        gint *attempts = g_hash_table_lookup(failed_attempts, ip);
        if (!attempts) {
            attempts = g_new0(gint, 1);
            *attempts = 1;
            g_hash_table_insert(failed_attempts, g_strdup(ip), attempts);
        } else {
            (*attempts)++;
        }
        
        g_print("Failed login attempt %d/%d from IP %s\n", *attempts, MAX_AUTH_ATTEMPTSAPP, ip);
        
        // Ban IP if too many failed attempts
        if (*attempts >= MAX_AUTH_ATTEMPTSAPP) {
            add_ip_to_banned_list(ip);
            g_hash_table_remove(failed_attempts, ip);
        }
        
        g_mutex_unlock(&auth_mutex);
        return FALSE;
    }
    
    // Successful login - reset attempts
    g_hash_table_remove(failed_attempts, ip);
    g_mutex_unlock(&auth_mutex);
    return TRUE;
}
// Modified authenticate_handler for compatibility
static gboolean authenticate_handler(GstRTSPAuth *auth, GstRTSPContext *ctx, gpointer user_data) {
    const gchar *ip = gst_rtsp_connection_get_ip(ctx->conn);
    
    // Get username and password from the context using compatible method
    const gchar *username = NULL;
    const gchar *password = NULL;
    g_print("auth ip count   %d  \n"  ,ip_banned_number) ;


    ip_banned_number++ ;
    
    g_print("auth ip count handler auth    %d  \n"  ,ip_banned_number) ;

    // Alternative method for older GStreamer versions
    if (ctx->token) {
        GstStructure *s = gst_rtsp_token_get_structure(ctx->token);
        if (s) {
            //admin
            gst_structure_get(s, "user", G_TYPE_STRING, &username,
                             "pass", G_TYPE_STRING, &password, NULL);
        }
    }
    
    if (!username || !password) {
        log_event(ip, "Missing credentials");
        return FALSE;
    }
    
    if (!check_auth_with_ban(ip, username, password)) {
        log_event(ip, "Authentication failed");
        return FALSE;
    }
    
    log_event(ip, "Authentication successful");
    return TRUE;
}

static gboolean is_ip_banned_v2(const gchar *client_ip) {
    FILE *file = fopen(BANNED_IP_FILE, "r");
    if (!file) {
        g_printerr("Could not open banned IP file\n");
        return FALSE;
    }

    char ip[128];
    while (fgets(ip, sizeof(ip), file)) {
        ip[strcspn(ip, "\r\n")] = 0;
        if (strcmp(ip, client_ip) == 0) {
            fclose(file);
            return TRUE;
        }
    }

    fclose(file);
    return FALSE;
}


/*   end part  ban  */




/*  banned app auth  */



static gboolean authenticate_handlerv2(GstRTSPAuth *auth, GstRTSPContext *ctx, gpointer user_data) {
    const gchar *ip = gst_rtsp_connection_get_ip(ctx->conn);
    
    // Get username and password from the context
    const gchar *username = NULL;
    const gchar *password = NULL;
    
    if (ctx->token) {
        GstStructure *s = gst_rtsp_token_get_structure(ctx->token);
        if (s) {
            gst_structure_get(s, "user", G_TYPE_STRING, &username,
                            "pass", G_TYPE_STRING, &password, NULL);
        }
    }
    
    if (!username || !password) {
        log_event(ip, "Missing credentials");
        return FALSE;  // Don't quit, just reject
    }
    
    // Check if IP is banned first
    if (is_ip_banned_v2(ip)) {
        log_event(ip, "Blocked banned IP attempt");
        return FALSE;
    }
    
    // Check credentials against configured values
    if (strcmp(username, app_state.username) != 0 || strcmp(password, app_state.password) != 0) {
        static GHashTable *failed_attempts = NULL;
        static GMutex auth_mutex;
        
        g_mutex_lock(&auth_mutex);
        if (!failed_attempts) {
            failed_attempts = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
        }
        
        // Track failed attempts per IP
        gint *attempts = g_hash_table_lookup(failed_attempts, ip);
        if (!attempts) {
            attempts = g_new0(gint, 1);
            *attempts = 1;
            g_hash_table_insert(failed_attempts, g_strdup(ip), attempts);
        } else {
            (*attempts)++;
        }
        
        g_mutex_unlock(&auth_mutex);
        
        log_event(ip, "Failed login attempt");
        g_print("Failed login attempt from %s (attempt %d)\n", ip, *attempts);
        
        // Don't quit application, just return FALSE to reject
        return FALSE;
    }
    
    log_event(ip, "Authentication successful");
    return TRUE;
}

int authentification_rtspv2(GstRTSPMediaFactory *factory, GstRTSPMountPoints *mounts, 
                        GstRTSPServer *server, gchar *username, gchar *password, gchar *msg) 
{
    GstRTSPToken *token;
    gchar *basic;
    GstRTSPAuth *auth = gst_rtsp_auth_new();

    // Set up roles
    gst_rtsp_media_factory_add_role(factory, "user",
        GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
        GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, TRUE, NULL);
    
    gst_rtsp_media_factory_add_role(factory, "admin",
        GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
        GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, TRUE, NULL);

    // Set up tokens
    token = gst_rtsp_token_new(GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING,
                              "anonymous", NULL);
    gst_rtsp_auth_set_default_token(auth, token);
    gst_rtsp_token_unref(token);

    // Admin token with configured credentials
    token = gst_rtsp_token_new(GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING,
                              "admin", NULL);
    basic = gst_rtsp_auth_make_basic(username, password);
    gst_rtsp_auth_add_basic(auth, basic, token);
    g_free(basic);
    gst_rtsp_token_unref(token);

    // Connect authentication handler
    g_signal_connect(auth, "accept-certificate", G_CALLBACK(authenticate_handlerv2), NULL);
    
    // Session management
    g_timeout_add_seconds(2, (GSourceFunc)timeoutcustom, server);
    g_timeout_add_seconds(10, (GSourceFunc)remove_sessions, server);
    
    gst_rtsp_server_set_auth(server, auth);
    g_object_unref(auth);

    g_print("Authentication configured for user: %s\n", username);
    return 1;
}








/* end test  */
















void log_message_auth(const char* message, const char* ip) {
    time_t now;
    time(&now);
    char timestr[20];
    strftime(timestr, sizeof(timestr), "[%Y-%m-%d %H:%M:%S]", localtime(&now));
    printf("%s %s %s\n", timestr, message, ip);
}


/** base 64 ***/

/* Base64 implementation */
static const char base64_chars[] = 
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

int base64_decode(const char *input, char *output) {
    int i, j;
    unsigned char char_array_4[4], char_array_3[3];
    int output_idx = 0;

    for (i = 0; input[i] != '\0' && input[i] != '='; i++) {
        const char *pos = strchr(base64_chars, input[i]);
        if (!pos) return -1; // Invalid character
        char_array_4[i % 4] = pos - base64_chars;
        
        if (i % 4 == 3) {
            char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
            char_array_3[1] = ((char_array_4[1] & 0xf) << 4) + ((char_array_4[2] & 0x3c) >> 2);
            char_array_3[2] = ((char_array_4[2] & 0x3) << 6) + char_array_4[3];

            for (j = 0; j < 3; j++)
                output[output_idx++] = char_array_3[j];
        }
    }

    if (i % 4) {
        for (j = i % 4; j < 4; j++)
            char_array_4[j] = 0;

        char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
        char_array_3[1] = ((char_array_4[1] & 0xf) << 4) + ((char_array_4[2] & 0x3c) >> 2);
        char_array_3[2] = ((char_array_4[2] & 0x3) << 6) + char_array_4[3];

        for (j = 0; j < i % 4 - 1; j++)
            output[output_idx++] = char_array_3[j];
    }

    output[output_idx] = '\0';
    return output_idx;
}


/** check conn **/
static gboolean check_connection(GstRTSPServer *server, GstRTSPClient *client,
                               GstRTSPContext *ctx, gpointer user_data) {
   
    const gchar *client_ip= gst_rtsp_connection_get_ip(gst_rtsp_client_get_connection(client));
    g_print (" **********  ip %s " , client_ip ) ; 
    log_message_auth("RTSP connection from", client_ip);
    return TRUE;
}

static void client_closed(GstRTSPClient *client, gpointer user_data) {
    const gchar *client_ip = gst_rtsp_connection_get_ip(client);
    log_message_auth("RTSP connection closed for", client_ip);
}



static gboolean authenticate(GstRTSPServer *server, GstRTSPClient *client,
                           GstRTSPContext *ctx, gpointer user_data) {
    const gchar *auth = NULL  ;
    GstRTSPResult res;
    res = gst_rtsp_message_get_header(ctx->request, GST_RTSP_HDR_AUTHORIZATION, &auth,0);
    if (res != GST_RTSP_OK) {
    // Handle error or missing header
    auth = NULL; // Ensure auth is NULL if header not found
    g_print("error  auth  null ") ;
    return FALSE ;
    }
    //const gchar *client_ip = ctx->conn->ip;
    const gchar *client_ip= gst_rtsp_connection_get_ip(gst_rtsp_client_get_connection(client));

    if (auth == NULL) {
        log_message("RTSP authentication missing from", client_ip);
        return FALSE;
    }

    char username[32] = {0};
    char password[32] = {0};

    if (strncmp(auth, "Basic ", 6) != 0) {
        log_message("RTSP unsupported auth type from", client_ip);
        return FALSE;
    }

    char decoded[BUFFER_SIZE];
    if (base64_decode(auth + 6, decoded) < 0) {
        log_message("RTSP invalid base64 encoding from", client_ip);
        return FALSE;
    }

    char* colon = strchr(decoded, ':');
    if (colon == NULL) {
        log_message("RTSP malformed credentials from", client_ip);
        return FALSE;
    }

    *colon = '\0';
    strncpy(username, decoded, 32);
    strncpy(password, colon + 1, 32);

           if (strcmp(username, app_state.username) == 0 &&
            strcmp(password, app_state.password) == 0) {
            log_message("RTSP authentication successful for", username);
            return TRUE;
        
    }

    log_message("RTSP authentication failed from", client_ip);
    return FALSE;
}

static gboolean check_connection_auth(GstRTSPServer *server, GstRTSPClient *client,
                               GstRTSPContext *ctx, gpointer user_data) {
    //const gchar *client_ip = ctx->conn->ip;
    const gchar *client_ip= gst_rtsp_connection_get_ip(gst_rtsp_client_get_connection(client));

    log_message("RTSP connection from", client_ip);
    return TRUE;
}



static GstRTSPFilterResult
check_token(GstRTSPServer *server, GstRTSPClient *client, GstRTSPToken *token, gpointer user_data) {
    const gchar *user_role;
    
    // Check if the token has a "role" set
    if (!gst_rtsp_token_get_string(token, GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE)) {
        g_print("No role in token, denying access\n");
        return GST_RTSP_FILTER_REMOVE; // Deny access
    }
    user_role  =  gst_rtsp_token_get_string(token, GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE);
    log_message("RTSP authentication successful for", user_role);

    if (g_strcmp0(user_role, "admin") == 0) {
        g_print("Admin access granted\n");
        return GST_RTSP_FILTER_KEEP; // Allow
    } else {
        g_print("Access denied for role: %s\n", user_role);
        return GST_RTSP_FILTER_REMOVE; // Deny
    }
}



int authentification_rtsp(GstRTSPMediaFactory *factory,GstRTSPMountPoints *mounts, GstRTSPServer *server,gchar *username,gchar *password,gchar *msg)
{

     g_print("auth %s %s  \n"  , username  , password) ;
     g_print("auth %s %s  %d  \n"  , username  , password,ip_banned_number) ;


    ip_banned_number++ ;


    GstRTSPToken *token;
    gchar *basic;
    GstRTSPAuth *auth;
    auth = gst_rtsp_auth_new ();
     /* allow user and admin to access this resource */
  gst_rtsp_media_factory_add_role (factory, "user",
      GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
      GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, TRUE, NULL);
  gst_rtsp_media_factory_add_role (factory, "admin",
      GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
      GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, TRUE, NULL);
  /* admin2 can look at the media but not construct so he gets a
   * 401 Unauthorized */
  gst_rtsp_media_factory_add_role (factory, "admin2",
      GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
      GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, FALSE, NULL);
  /* Anonymous user can do the same things as admin2 on this resource */
  gst_rtsp_media_factory_add_role (factory, "anonymous",
      GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
      GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, FALSE, NULL);

    

    //auth = create_authentication();

      /* make default token, it has no permissions */
  token =
      gst_rtsp_token_new (GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING,
      "anonymous", NULL);
  gst_rtsp_auth_set_default_token (auth, token);
  gst_rtsp_token_unref (token);

  /* make user token */
  token =
      gst_rtsp_token_new (GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING,
      "user", NULL);
  basic = gst_rtsp_auth_make_basic ("user", "password");
  gst_rtsp_auth_add_basic (auth, basic, token);
  g_free (basic);
  gst_rtsp_token_unref (token);

  /* make admin token */
  token =
      gst_rtsp_token_new (GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING,
      "admin", NULL);
  basic = gst_rtsp_auth_make_basic (username, password);
  gst_rtsp_auth_add_basic (auth, basic, token);
  g_free (basic);
  gst_rtsp_token_unref (token);


  /* make admin2 token */
  token =
      gst_rtsp_token_new (GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING,
      "admin2", NULL);
  basic = gst_rtsp_auth_make_basic ("admin2", "power2");
  gst_rtsp_auth_add_basic (auth, basic, token);
  g_free (basic);
  gst_rtsp_token_unref (token);
  
   
    // Add our custom authentication handler
    g_signal_connect(auth, "accept-certificate", G_CALLBACK(authenticate_handler), NULL);
      
    
    
    gst_rtsp_server_set_auth(server, auth);
    g_object_unref(auth);

    g_timeout_add_seconds (2, (GSourceFunc) timeoutcustom, server);
  
    g_timeout_add_seconds(10, (GSourceFunc) remove_sessions, server);

    
    g_print(msg);
    g_print("auth %s %s  %d  \n"  , username  , password,ip_banned_number) ;

      current_token =  1 ;

     g_print("auth %s %s  %d current user flag = %d token = %d   \n"  , username  , password,ip_banned_number,current_user ,current_token ) ;


    return app_state.flag_auth ;


}











int authentification_rtsp_static(GstRTSPMediaFactory *factory,GstRTSPMountPoints *mounts, GstRTSPServer *server,gchar *username,gchar *password,gchar *msg)
{

    g_print("auth %s %s  %d  \n"  , username  , password,ip_banned_number) ;


    ip_banned_number++ ;
    GstRTSPToken *token;
    gchar *basic;
    GstRTSPAuth *auth;
    auth = gst_rtsp_auth_new ();
     /* allow user and admin to access this resource */
  gst_rtsp_media_factory_add_role (factory, "user",
      GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
      GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, TRUE, NULL);
  gst_rtsp_media_factory_add_role (factory, "admin",
      GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
      GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, TRUE, NULL);
  /* admin2 can look at the media but not construct so he gets a
   * 401 Unauthorized */
  gst_rtsp_media_factory_add_role (factory, "admin2",
      GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
      GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, FALSE, NULL);
  /* Anonymous user can do the same things as admin2 on this resource */
  gst_rtsp_media_factory_add_role (factory, "anonymous",
      GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
      GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, FALSE, NULL);

    gst_rtsp_media_factory_add_role (factory, "admin3",
      GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
      GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, FALSE, NULL);

    

    //auth = create_authentication();

      /* make default token, it has no permissions */
  token =
      gst_rtsp_token_new (GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING,
      "anonymous", NULL);
  gst_rtsp_auth_set_default_token (auth, token);
  gst_rtsp_token_unref (token);

  /* make user token */
  token =
      gst_rtsp_token_new (GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING,
      "user", NULL);
  basic = gst_rtsp_auth_make_basic ("user", "password");
  gst_rtsp_auth_add_basic (auth, basic, token);
  g_free (basic);
  gst_rtsp_token_unref (token);

  /* make admin token */
  token =
      gst_rtsp_token_new (GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING,
      "admin", NULL);
  basic = gst_rtsp_auth_make_basic (username, password);
  gst_rtsp_auth_add_basic (auth, basic, token);
  g_free (basic);
  gst_rtsp_token_unref (token);


  /* make admin2 token */
  token =
      gst_rtsp_token_new (GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING,
      "admin2", NULL);
  basic = gst_rtsp_auth_make_basic ("admin2", "power2");
  gst_rtsp_auth_add_basic (auth, basic, token);
  g_free (basic);
  gst_rtsp_token_unref (token);


  /* make admin3 token */
  g_print("username app_state.username = %s, app_state.password = %s",app_state.username, app_state.password);
  token =
      gst_rtsp_token_new (GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING,
      "admin3", NULL);
     basic = gst_rtsp_auth_make_basic (app_state.username, app_state.password);
     gst_rtsp_auth_add_basic (auth, basic, token);
     g_free (basic);
     gst_rtsp_token_unref (token);
  
    
    gst_rtsp_server_set_auth(server, auth);
    g_object_unref(auth);

    g_timeout_add_seconds (2, (GSourceFunc) timeoutcustom, server);
  
    g_timeout_add_seconds(10, (GSourceFunc) remove_sessions, server);


    
    g_print(msg);
    g_print("auth %s %s  %d  \n"  , username  , password,ip_banned_number) ;


}




// Callback to shut down server if banned IP connects
static void client_connected_callback(GstRTSPServer *server, GstRTSPClient *client, gpointer user_data) {
    const gchar *ip = gst_rtsp_connection_get_ip(gst_rtsp_client_get_connection(client));
    g_print("Client connected from IP: %s\n", ip);
    app_state.rtspconnectip = g_strdup(ip) ;
    ip_sig1 = g_strdup(ip);
    g_print("ip is  *************   %s \n" ,  ip_sig1) ;
    g_print(" **************  %s  ***********  \n" , app_state.rtspconnectip ) ; 
    if (is_ip_banned(ip)) {
        g_printerr("BANNED IP DETECTED: %s. Shutting down server.\n", ip);
        GMainLoop *loop = (GMainLoop *)user_data;
        g_main_loop_quit(loop);
    }
    
}
void log_event(const gchar *ip, const gchar *event)
{
  FILE *log_file = fopen("auth_log.txt", "a+");
  if (!log_file)
    return;
  
  time_t now = time(NULL);
  char timestr[64];
  strftime(timestr, sizeof(timestr), "%Y-%m-%d %H:%M:%S", localtime(&now));
  
  g_print("ip is %s" ,  ip);
  if(ip != NULL )
  fprintf(log_file, "[%s] IP: %s - %s\n", timestr, ip, event);
  fclose(log_file);
}


int runner(int argc, const char *argv[], const char *config_file_arg, const char *text_file_arg) {
    gchar *s1_uri_from_config = NULL, *s2_uri_from_config = NULL;
    gint interval_from_config;
    guint color_from_config;
    guint port_from_config;

    gchar *username  , *password ;
    gint flag_auth_file  ;


    app_state.config_filename = g_strdup(config_file_arg);
    app_state.text_filename = g_strdup(text_file_arg);

    if (!read_config_file(app_state.config_filename, &s1_uri_from_config, &s2_uri_from_config,
                        &interval_from_config, &color_from_config, &port_from_config)) {
        g_printerr("Critical: Error reading initial config file '%s'. Using placeholder defaults.\n", app_state.config_filename);
        s1_uri_from_config = g_strdup("error://dummy_stream1_config_read_failed");
        s2_uri_from_config = g_strdup("error://dummy_stream2_config_read_failed");
        interval_from_config = 15;
        color_from_config = 0xFF00FF00;
        port_from_config = atoi(DEFAULT_RTSP_PORT_STR);
    }

    if (!read_config_auth_file(app_state.config_filename, &username, &password,
                        &flag_auth_file)) {
        g_printerr("Critical: Error reading initial config file '%s'. Using placeholder defaults.\n", app_state.config_filename);
        password = g_strdup("power");
        username = g_strdup("admin");
        flag_auth_file = 0;
       
    }

    g_print("Initial Config: Port=%u, Interval=%ds, Color=0x%08X\n", port_from_config, interval_from_config, color_from_config);
    g_print("Stream 1 URI: %s\n", s1_uri_from_config);
    g_print("Stream 2 URI: %s\n", s2_uri_from_config);
    
    gst_init(&argc, (char ***)&argv);
    g_mutex_init(&app_state.lock);

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_signal;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    
   

    app_state.stream1_uri = s1_uri_from_config;
    app_state.stream2_uri = s2_uri_from_config;
    app_state.switch_interval = interval_from_config;
    app_state.text_color = color_from_config;
    app_state.current_video_is_stream2 = FALSE;
    app_state.loop = g_main_loop_new(NULL, FALSE);
    app_state.server = gst_rtsp_server_new();
    
    /*
       state_auth 
    */
    app_state.username = username ;
    app_state.password = password ; 
    app_state.flag_auth =  flag_auth_file  ;
    char service_port_str[10];
    g_snprintf(service_port_str, sizeof(service_port_str), "%u", port_from_config);
    gst_rtsp_server_set_service(app_state.server, service_port_str);
    g_print("RTSP server service configured for port: %s\n", service_port_str);
    int flag_auth   = 0;
    if(argc <2)
    flag_auth  = 0;

     // Check if argv[2] exists (i.e., argc > 2)
    if (argc > 2 && argv[2][0] != '\0') {
        // Then check if argv[3] exists
        if (argc > 3 && argv[3][0] != '\0') {
            flag_auth = atoi(argv[3]);
        }
    } else {
        flag_auth = 0;
    }
    printf("flag_auth = %d\n", flag_auth);
    

    
    // Setup basic authentication
    if(flag_auth_old == 1){
    GstRTSPAuth *auth = gst_rtsp_auth_new();

    gchar *basic_token = gst_rtsp_auth_make_basic("admin", "password");
    GstRTSPPermissions *permissions = gst_rtsp_permissions_new();
    gst_rtsp_permissions_add_role(permissions, "user", GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE, NULL);

    GstRTSPToken *token2 = gst_rtsp_token_new(GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING, "user", NULL);
    gst_rtsp_auth_add_basic(auth, basic_token, token2);
    gst_rtsp_token_unref(token2);
    g_free(basic_token);
    GstRTSPToken *token = gst_rtsp_token_new(GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE, NULL);
    gst_rtsp_auth_set_default_token(auth, token);
   
    g_print("hello is here ");
    gst_rtsp_server_set_auth(app_state.server, auth);
    gst_rtsp_token_unref(token);

    }
    





   
    int inotify_fd, wd;

    setlocale(LC_ALL, "");

    inotify_fd = inotify_init();
    if (inotify_fd == -1) {
        g_printerr("Erreur lors de l'initialisation d'inotify: %s\n", strerror(errno));
        return -1;
    }

    wd = inotify_add_watch(inotify_fd, app_state.config_filename, IN_MODIFY);
    if (wd == -1) {
        g_printerr("Erreur lors de l'ajout d'un watch sur le fichier de configuration: %s\n", strerror(errno));
        close(inotify_fd);
        return -1;
    }


    GstRTSPMountPoints *mounts = gst_rtsp_server_get_mount_points(app_state.server);
    GstRTSPMediaFactory *factory = gst_rtsp_media_factory_new();
    gchar * pipeline_char ; 

    int ww=26;
    g_print("videotestsrc is-live=true ! \n");
    if(flag_shadow==1){
    pipeline_char =   g_strdup_printf(
    "( "
    //"videotestsrc is-live=true ! "
    "input-selector name=main_selector ! "
    "videoconvert ! "
    "videorate ! "
    "video/x-raw,framerate=%s,pixel-aspect-ratio=1/1 ! "
    "queue max-size-buffers=3 ! "
    "textoverlay name=main_textoverlay text=\"Live\" valignment=bottom halignment=center font-desc=\"Sans, %d\" shaded-background=true line-align-mode=baseline line-alignment=center wrap-mode=word wrap=true shading-color=0x00000080  ! "
   
    "videoscale ! video/x-raw,width=%d,height=%d ! "
    "queue ! "
    "x264enc tune=zerolatency key-int-max=30 speed-preset=ultrafast bitrate=5000 ! "
    "rtph264pay name=pay0 pt=96 "
    ")",
    FRAMERATE ,BASE_FONT_SIZE, WIDTH, HEIGHT
); }else  {
    pipeline_char =   g_strdup_printf(
    "( "
    
    "input-selector name=main_selector ! "
    "videoconvert ! "
    "videorate ! "
    "video/x-raw,framerate=%s,pixel-aspect-ratio=1/1 ! "
    "queue max-size-buffers=3 ! "
    "textoverlay name=main_textoverlay text=\"Live\" valignment=bottom halignment=center font-desc=\"Sans, %d\"  line-align-mode=baseline line-alignment=center wrap-mode=word wrap=true  ! "
    "videoscale ! video/x-raw,width=%d,height=%d ! "
    "queue ! "
    "x264enc tune=zerolatency key-int-max=30 speed-preset=ultrafast bitrate=5000 ! "
    "rtph264pay name=pay0 pt=96 "
    ")",
    FRAMERATE ,BASE_FONT_SIZE, WIDTH, HEIGHT 
    );

    
}
    
    gchar *pieplinetext = g_strdup(
          "( input-selector name=main_selector ! "
          "queue max-size-buffers=300 ! "
          "videoconvert ! textoverlay name=main_textoverlay valignment=bottom halignment=center font-desc=\"Sans, 20\" text=\"Loading...\" ! "
          "videoscale ! video/x-raw,width=1920,height=1080 ! "
          "queue ! "
          "x264enc tune=zerolatency speed-preset=ultrafast bitrate=5000 ! rtph264pay name=pay0 pt=96 )"

    );
    
    gst_rtsp_media_factory_set_launch(factory,pieplinetext);
    gst_rtsp_media_factory_set_shared(factory, TRUE);
    g_signal_connect(factory, "media-configure", G_CALLBACK(media_configure), NULL);

    char mount_point_path[64];
    g_snprintf(mount_point_path, sizeof(mount_point_path), "/video%u", port_from_config);
    gst_rtsp_mount_points_add_factory(mounts, mount_point_path, factory);
    g_print("RTSP factory mounted at: %s\n", mount_point_path);
    // Connect callback to check IP
    g_signal_connect(app_state.server, "client-connected", G_CALLBACK(client_connected_callback), app_state.loop);
    FILE *ipfile  =NULL ;
    if(flag_auth == 1 || app_state.flag_auth == 1) {
        
        gchar *msg =  g_strdup_printf("RTSP factory mounted at video %s %s %s:%s@<ip>:%d/video%d \n",username,password,username,password,port_from_config , port_from_config ); 
        g_print(msg); 
        g_print("login " ) ;
        ip_sig1  == NULL ?  "127.0.0.1" : ip_sig1;
        g_print("client connected is %s " , ip_sig1   ) ;
        
         
        log_event(ip_sig1, "client connected  avec authentiifcation");
        
        

        authentification_rtsp(factory,mounts,app_state.server,username,password,msg);
        // Later, attach this to a URL handler
       
        if(ip_banned_number>2) {
            ipfile    = fopen("bannedip.txt","a+");
            fprintf(ipfile ,"%s\n" , ip_sig1);
            log_event(ip_sig1, "AUTH FAILURE");
            g_print("Auth failed for IP: %s (%d attempts)\n", ip_sig1 ,ip_banned_number);
            log_unauthorized_access_file(ip_sig1);
            fclose (ipfile);
            //authentification_rtspv2(factory,mounts,app_state.server,username,password,msg);

        }


    }
    g_object_unref(mounts);
    // Hook up client IP check
    

    if (gst_rtsp_server_attach(app_state.server, NULL) == 0) {
        g_printerr("CRITICAL: Failed to attach RTSP server to main context.\n");
        g_free(app_state.config_filename);
        g_free(app_state.text_filename);
        g_free(app_state.stream1_uri);
        g_free(app_state.stream2_uri);
        g_object_unref(app_state.server);
        g_main_loop_unref(app_state.loop);
        gst_deinit();
        return EXIT_FAILURE;
    }

    Thread_Svideo(1, service_port_str, 'P', "log_server.log");
     
    
    char ip_address_buffer[128] = "127.0.0.1";
    if (get_ip_address(ip_address_buffer) != 0) {
        g_warning("Could not get local IP address using 'get_ip_address'; defaulting to %s for display.", ip_address_buffer);
    }

     
    current_user=1 ;

    g_signal_connect(app_state.server, "client-connected", G_CALLBACK(rtsp_client_connected), NULL);
    
    

    g_signal_connect(app_state.server, "client-connected", G_CALLBACK(on_client_connected), NULL);
    // Start file watcher thread
    g_print("Start file watcher thread");
     pthread_t thread;
    if (pthread_create(&thread, NULL, file_watcher_thread, &app_state) != 0) {
        g_printerr("Error creating file watcher thread\n");
        return -1;
    }
    g_print("RTSP server streaming at: rtsp://%s:%s%s\n", ip_address_buffer, service_port_str, mount_point_path);
    //g_signal_connect(app_state.server, "client-connected", G_CALLBACK(client_connected_callback), app_state.loop);

    

    if (pthread_create(&app_state.logger_thread_handle, NULL, logger_thread_func, NULL) != 0) {
        g_warning("Failed to create logger thread.");
    }
    if (pthread_create(&app_state.overlay_thread_handle, NULL, overlay_updater_thread_func, NULL) != 0) {
        g_warning("Failed to create overlay updater thread.");
    }
    if (pthread_create(&app_state.config_thread_handle, NULL, config_watcher_thread_func, NULL) != 0) {
        g_warning("Failed to create config watcher thread.");
    }

    if (app_state.switch_interval > 0) {
        g_timeout_add_seconds(app_state.switch_interval, switch_video, NULL);
        g_print("Automatic video switching enabled every %d seconds.\n", app_state.switch_interval);
    } else {
        g_warning("Automatic video switching disabled due to interval <= 0 (%d seconds).\n", app_state.switch_interval);
    }

    pthread_create(&app_state.overlay_thread, NULL, overlay_updater_thread_func, NULL);
    pthread_create(&app_state.logger_thread, NULL, logger_thread_func, NULL);
       


    // Create argument for threads
    void** arg1 = malloc(2 * sizeof(void*));
    arg1[0] = (void*)1;
    arg1[1] = (void*)app_state.stream1_uri;

    void** arg2 = malloc(2 * sizeof(void*));
    arg2[0] = (void*)2;
    arg2[1] = (void*)app_state.stream2_uri;

    // Create threads for source branches
    pthread_create(&app_state.source1_thread, NULL, create_source_branch_thread, arg1);
    pthread_create(&app_state.source2_thread, NULL, create_source_branch_thread, arg2);
    // Commencer  mise a   jour de code toutes les secondes
    g_timeout_add_seconds(1, check_file_update, NULL);
    g_timeout_add_seconds(1, check_file_update_config, NULL);
    
    
   // m_show();
    g_print("Starting GMainLoop. Press Ctrl+C to exit.\n");
    g_main_loop_run(app_state.loop);
    banned();
    inotify_rm_watch(inotify_fd, wd);
    close(inotify_fd);
    pthread_join(thread, NULL);

    g_print("GMainLoop exited. Cleaning up...\n");
    g_mutex_clear(&app_state.lock);
    g_main_loop_unref(app_state.loop);
    g_object_unref(app_state.server);
    g_free(app_state.stream1_uri);
    g_free(app_state.stream2_uri);
    g_free(app_state.config_filename);
    g_free(app_state.text_filename);
    

    gst_deinit();
    g_print("Cleanup complete. Application terminated.\n");
    return 0;
}


// Load IPs from ip.txt
int load_allowed_ips_aut(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        printf("[ERROR] Could not open IP whitelist file: %s\n", filename);
        return 0;
    }

    allowed_ip_count = 0;
    char buffer[256];
    while (fgets(buffer, sizeof(buffer), file) && allowed_ip_count < MAX_ALLOWED_IPS) {
        buffer[strcspn(buffer, "\r\n")] = 0;
        if (strlen(buffer) > 0) {
            strncpy(allowed_ips[allowed_ip_count++], buffer, MAX_IP_LENGTH - 1);
        }
    }

    fclose(file);
    return 1;
}

// Check if IP is allowed
int is_ip_allowed_aut(const char *ip) {
    int i = 0;
    for ( ; i < allowed_ip_count; i++) {
        printf("%s" ,allowed_ips[i] );
        if (strcmp(allowed_ips[i], ip) == 0) {
            return 1;
        }
    }
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        g_printerr("Usage: %s <config_file.txt> <text_overlay_file.txt>\n", argv[0]);
        g_printerr("Example: %s stream_config.txt text_overlay.txt\n", argv[0]);
        return EXIT_FAILURE;
    }

#ifndef BUF_SIZE
#define BUF_SIZE 128
#endif

    char ip_addr_main_log[BUF_SIZE];
    
    if (get_ip_address(ip_addr_main_log) == 0) {
        Thread_Svideo(0, ip_addr_main_log, 'I', "log_server.log");
    } else {
        Thread_Svideo(0, "UNKNOWN_IP", 'E', "log_server.log");
    }
   

    if (is_ip_authorized_file(ip_addr_main_log)) {
        log_unauthorized_access_file(ip_addr_main_log);
        g_print("ip = %s" ,  app_state.rtspip);
        printf("Acc s refus  pour l'adresse IP : %s\n", ip_addr_main_log);
        
    }
   CheckIPArgs checkip_  = {.ip_to_check = ip_addr_main_log  ,  .result=0};
    checkip (checkip_);

    char current_time[20];  // Format: "YYYY-MM-DD HH:MM:SS"

    // Get the current time
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);

    // Format the time using strftime
    strftime(current_time, sizeof(current_time), "%Y-%m-%d %H:%M:%S", tm_info);

    // Output the formatted time
    printf("Current Time: %s\n", current_time);
    // Example data to insert
    //const char *event_time = "2025-07-07 12:00:00";
    srand(time(NULL));

    // Generate dynamic data
    
    int user_id = generate_random_user_id();
    char affected_id[MAX_AFFECTED_ID_LENGTH];
    generate_random_string(affected_id, MAX_AFFECTED_ID_LENGTH);
    int car_number = 5;
    char *user_id_char =  (char  * ) malloc (  car_number );
    const char *ip_address = "192.168.1.100";
    const char *event_type = "login";
    const char *event_description = "User logged in";
    const char *status = "online";
    const char *affected_table = "user_table";
    sprintf(user_id_char,"%d"  ,  user_id);


    savelog (affected_id,current_time);
    
    int app_main = 0 ;
    if (app_main == 1)
    main_datainsert(current_time , user_id,checkip_.ip_to_check , event_description , event_type , status , affected_table,affected_id);
    

    if (app_state.flag_auth == 1 )
    g_print("example  for auth app rtsp://admin:power1234@152.228.142.4:8550/video8550 \n" ) ;

    return runner(argc, (const char **)argv, argv[1], argv[2]);
}






