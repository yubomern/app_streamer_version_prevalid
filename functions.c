#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "functions.h"

#define MAX_BUF_STR 1024
#define USERIPFILE "user_ip.txt"
#define STREAMCONFIG "stream_config.txt"

typedef struct {
    char *buffer;
    char string_data[MAX_BUF_STR];
    size_t len;
    int pos;
} StringM;

typedef struct {
    char *result;
    int pos;
} DataM;

typedef struct {
    char ip[64];
    int status_user;
} USERIPM;
String *replaceSubStr(const char *s, const char *s1, const char *s2) {
    if (!s || !s1 || !s2 || strlen(s1) == 0)
        return NULL;

    StringM *string = (String *)malloc(sizeof(String));
    if (!string) return NULL;

    memset(string->string_data, 0, MAX_BUF_STR);
    string->buffer = (char *)malloc(MAX_BUF_STR);
    if (!string->buffer) {
        free(string);
        return NULL;
    }

    size_t i = 0;
    size_t slen = strlen(s), s1len = strlen(s1);
    
    while (i < slen) {
        if (i + s1len <= slen && strncmp(&s[i], s1, s1len) == 0) {
            strcat(string->string_data, s2);
            i += s1len;
			string->len ++ ;
        } else {
            size_t len = strlen(string->string_data);
			int dif=((int)MAX_BUF_STR )- 1;
            if ((len < dif))
                string->string_data[len] = s[i];
			
            i++;
			string->len ++ ;
        }
    }

    strcpy(string->buffer, string->string_data);
    string->len = strlen(string->string_data);
    return string;
}

DataF * findpatern(const char *src, const char *rep) {
    if (!src || !rep || strlen(rep) == 0)
        return NULL;

    char *result = strstr(src, rep);
    if (!result) return NULL;

    DataF *data = malloc(sizeof(DataF));
    if (!data) return NULL;

    data->pos = result - src;
    data->result = strdup(result);  // Safe duplication
    return data;
}

String* replaceSubStrv1(char *s, char *s1, char *s2) {
    if (!s || !s1 || !s2 || strlen(s1) == 0)
        return NULL;

    String *string = malloc(sizeof(String));
    if (!string) return NULL;

    string->buffer = malloc(MAX_BUF_STR);
    if (!string->buffer) {
        free(string);
        return NULL;
    }

    memset(string->string_data, 0, MAX_BUF_STR);
    string->len = 0;

    size_t slen = strlen(s), serlen = strlen(s1);
    size_t i  ;
    for (i= 0; i < slen;) {
        if (i + serlen <= slen && strncmp(&s[i], s1, serlen) == 0) {
            strncat(string->string_data, s2, MAX_BUF_STR - strlen(string->string_data) - 1);
            i += serlen;
        } else {
            size_t len = strlen(string->string_data);
            if (len + 1 < MAX_BUF_STR) {
                string->string_data[len] = s[i];
                string->string_data[len + 1] = '\0';
            }
            i++;
        }
    }

    strcpy(string->buffer, string->string_data);
    string->len = strlen(string->string_data);
    return string;
}

void insertUserstatus(USERIP userIp) {
    FILE *file = fopen(USERIPFILE, "a+");
    if (!file) {
        perror("error opening file");
        return;
    }

    fprintf(file, "%s %d\n", userIp.ip, userIp.status_user);
    fclose(file);
}

void insertPortstream_config(char *port, const char *fileinput) {
    FILE *finput = fopen(fileinput, "r");
    if (!finput) {
        perror("error opening input file");
        return;
    }

    FILE *foutput = fopen(STREAMCONFIG, "w+");
    if (!foutput) {
        perror("error opening output file");
        fclose(finput);
        return;
    }

    char buffer[MAX_BUF_STR];
    while (fgets(buffer, sizeof(buffer), finput)) {
        DataM *data = findpatern(buffer, "port=");
        
        if (data) {
            char portnew[16] = {0};
            printf("pos is  %d %s" , data->pos , data->result);
            printf("%s \n" ,  buffer ) ;
            strncpy(portnew, &buffer[data->pos + 5], sizeof(portnew) - 1);  // skip "port="
            fprintf(foutput, "%s\n", data->result);
            free(data->result);
            free(data);
            break;
        } else {
              continue;
        }
    }

    fclose(finput);
    fclose(foutput);
}
