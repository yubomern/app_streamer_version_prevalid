#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

#define MAX_BUF_STR  1024 << 2

#define MAX_LEN_DATA 1024 
#define MAX_len_EMAIL  512
#define LEN_IP 24


#define  BANNEDIPFILE "bannedip.txt"
#define STREAMCONFIG "stream_config.txt"
#define TENTATIVE "tentative.txt"
#define USERIPFILE "user_ip.txt"


typedef struct DataF DataF  ;
typedef struct String String ;

typedef struct Node Node  ;
typedef struct DNode DNode  ;
struct DNode  {
  
	int a ;
	FILE *redlog  ;
	char video_source  [MAX_LEN_DATA] ;
	char text_source  [MAX_LEN_DATA] ;
	
	
};




struct DataF 
{
    /* data */
    int pos ;
    char *result ;
};


struct String {
	
   size_t  len ; 
   int pos  ;
   char *buffer  ;
   char string_data [MAX_BUF_STR];
};

typedef struct USERIP USERIP ;

struct USERIP{
    char ip[LEN_IP];
    int status_user  ;


};
DataF  *findpatern(const char *src  , const char *rep);
String *replaceSubStr(const char *s, const char *s1, const char *s2);
String *  replaceSubStrv1 (  char * s , char *s1 , char *s2);


void insertUserstatus (USERIP userIp) ;
void insertPortstream_config(char *port  , const char *fileinput  ) ;


