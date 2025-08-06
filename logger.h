#ifndef LOGGER_H
#define LOGGER_H

void initLogQueue();
void logMessage(const char *message);
void closeLogQueue();

#endif // LOGGER_H
