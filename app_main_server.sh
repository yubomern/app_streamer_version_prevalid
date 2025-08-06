#!/bin/bash

# Set default values for file1 and file2
file1="stream8555.txt"
file2="text8555.txt"

file3 = "stream_config.txt"
# Check if arguments are provided, and override the default values if they are
if [ $# -eq 2 ]; then
    file1=$1
    file2=$2
fi

# Call the executable ./app_rtsp_server_prod_v3_auth_ban with file1 and file2 as arguments
./app_rtsp_server_prod_v3_auth_ban "$file1" "$file2"



