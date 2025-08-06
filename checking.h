// checking.h
#ifndef CHECKING_H
#define CHECKING_H

#include <stdbool.h>

bool is_ip_authorized(const char *ip, const char *ip_file);
void save_banned_ip(const char *ip, const char *ban_file);

#endif // CHECKING_H
