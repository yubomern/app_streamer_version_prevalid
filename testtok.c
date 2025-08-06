#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main() {
    const char *reader2 = "rtsp://video";  // Example URL

    // Step 1: Use strstr to find the position of ':'
    char *buftype = strstr(reader2, ":");
    if (buftype != NULL) {
        int pos = buftype - reader2;  // Calculate the position of the colon
        printf("Colon found at position: %d\n", pos);
    } else {
        printf("Colon not found!\n");
        return 1;
    }

    // Step 2: Use strtok to split the string into protocol and the rest of the URL
    char *copy = strdup(reader2);  // Make a copy of the string because strtok modifies the original string
    if (copy == NULL) {
        perror("Memory allocation failed");
        return 1;
    }

    char *token = strtok(copy, ":");  // Extract the protocol before the colon
    if (token != NULL) {
        printf("Video protocol: %s\n", token);  // Should print "rtsp"
    } else {
        printf("Failed to extract protocol type\n");
    }

    // Step 3: Extract the remaining part of the URL (after the colon)
    token = strtok(NULL, ":");  // Get the part after the colon
    if (token != NULL) {
        printf("Rest of the URL: %s\n", token);  // Should print "video"
    } else {
        printf("Failed to extract the rest of the URL\n");
    }

    // Step 4: Free the allocated memory for the copy of the string
    free(copy);

    return 0;
}
