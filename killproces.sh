#!/bin/bash

# Check if port number is provided
if [ -z "$1" ]; then
    echo "Usage: $0 <port_number>"
    exit 1
fi

PORT=$1

# Find the process ID using the port
PID=$(lsof -ti :$PORT)

if [ -z "$PID" ]; then
    echo "No process found using port $PORT"
    exit 0
fi

echo "Killing process $PID using port $PORT"
kill -9 $PID

# Verify the process was killed
if [ -z "$(lsof -ti :$PORT)" ]; then
    echo "Successfully killed process $PID"
else
    echo "Failed to kill process using port $PORT"
    exit 1
fi


./status logout
