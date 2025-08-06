#!/bin/bash

# Check for 2 arguments
if [ "$#" -ne 2 ]; then
  echo "Usage: $0 source_file target_file"
  exit 1
fi

SOURCE_FILE="$1"
TARGET_FILE="$2"

# Check if source file exists
if [ ! -f "$SOURCE_FILE" ]; then
  echo "Error: Source file '$SOURCE_FILE' not found."
  exit 2
fi

# Read and extract the line with port=1
PORT_LINE=$(grep '^port=' "$SOURCE_FILE")

# Check if such a line was found
if [ -z "$PORT_LINE" ]; then
  echo "No line with 'port=' found in $SOURCE_FILE."
  exit 3
fi

# Copy to target file (overwrite or append)
echo "$PORT_LINE" > "$TARGET_FILE"

echo "Copied: '$PORT_LINE' to $TARGET_FILE"
