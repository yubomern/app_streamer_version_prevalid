#ifndef SQLINSERT_H
#define SQLINSERT_H

#include <mysql/mysql.h>

// Define constants for MySQL connection parameters
#define DB_HOST "162.55.135.240"
#define DB_USER "u_flux_RSTP"
#define DB_PASS "#flux_RSTP#!!"
#define DB_NAME "EAGLE_Master"
#define DB_TABLE "audit_log"
#define LOG_FILE "connection_log.txt"

// Function declarations
void log_messagesql(const char *message);
int insert_data(MYSQL *conn, const char *event_time, const char *user_id, const char *ip_address, 
                const char *event_type, const char *event_description, const char *status, 
                const char *affected_table, const char *affected_id);

#endif // SQLINSERT_H
