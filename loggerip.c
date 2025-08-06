#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

#include "loggerip.h"



void savelog (const char  * dstring , const char  *ip) 
{


    FILE *filo = NULL  ;

    filo = fopen(IP_LOOGER,"a+") ;

    if(!filo)perror("error   opend  file");

    fprintf(filo, " \t ip is %s   cuurent tile  %s   text  is  %s \n" ,  ip , dstring , ip);

    fclose (filo);

}
