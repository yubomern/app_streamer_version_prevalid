#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mysql/mysql.h>

#define DB_HOST "voip.alip.be"
#define DB_USER "u_flux_RSTP"
#define DB_PASS "#flux_RSTP#!!"
#define DB_NAME "EAGLE_local"
#define DB_TABLE "audit_log"
#define LOG_FILE "connection_log.txt"

// Structure to hold database connection data
typedef struct {
    MYSQL *conn;
    MYSQL_RES *res;
    MYSQL_ROW row;
} Appsql;

// Function to log messages to a file
void log_message(const char *message) {
    FILE *logfile = fopen(LOG_FILE, "a");
    if (logfile == NULL) {
        perror("Failed to open log file!");
        return;
    }
    fprintf(logfile, "%s\n", message);
    fclose(logfile);
}

// Function to fetch and display data from the database
int fetch_data(Appsql *sqldata) {
    const char *query = "SELECT log_id, event_time, user_id, ip_address, event_type, event_description, status, affected_table, affected_id FROM audit_log";

    // Execute the query
    if (mysql_query(sqldata->conn, query)) {
        log_message("Error executing fetch query");
        log_message(mysql_error(sqldata->conn));
        return -1;
    }

    // Store the result
    sqldata->res = mysql_store_result(sqldata->conn);
    if (sqldata->res == NULL) {
        log_message("Error storing result of fetch");
        log_message(mysql_error(sqldata->conn));
        return -1;
    }

    // Print the header
    printf("Fetching data from audit_log:\n");
    printf("-------------------------------------------------------------\n");
    printf("%-10s %-20s %-10s %-20s %-20s %-30s %-10s %-15s %-10s\n", 
           "log_id", "event_time", "user_id", "ip_address", "event_type", "event_description", "status", "affected_table", "affected_id");
    printf("-------------------------------------------------------------\n");

    // Fetch and display the rows
    while ((sqldata->row = mysql_fetch_row(sqldata->res)) != NULL) {
        printf("%-10s %-20s %-10s %-20s %-20s %-30s %-10s %-15s %-10s\n", 
               sqldata->row[0], sqldata->row[1], sqldata->row[2], sqldata->row[3], 
               sqldata->row[4], sqldata->row[5], sqldata->row[6], sqldata->row[7], sqldata->row[8]);
    }

    // Free the result
    mysql_free_result(sqldata->res);
    return 0;
}

int main() {
    // Initialize MySQL connection
    MYSQL *conn = mysql_init(NULL);
    if (conn == NULL) {
        log_message("MySQL initialization failed.");
        exit(EXIT_FAILURE);
    }

    // Connect to the database
    if (mysql_real_connect(conn, DB_HOST, DB_USER, DB_PASS, DB_NAME, 0, NULL, 0) == NULL) {
        log_message("MySQL connection failed.");
        log_message(mysql_error(conn));
        mysql_close(conn);
        exit(EXIT_FAILURE);
    }

    Appsql sqldata = { conn, NULL, NULL };
    
    // Fetch and print data from audit_log
    if (fetch_data(&sqldata) != 0) {
        log_message("Failed to fetch data from the database.");
        mysql_close(conn);
        exit(EXIT_FAILURE);
    }

    // Cleanup and close the connection
    mysql_close(conn);
    return 0;
}
