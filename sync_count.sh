#!/bin/bash

COUNT_SYSFILE=/sys/bus/platform/devices/counter__platform/counter
COUNTER_FILE=/var/local/sysfs_count/counter.txt

case "$1" in
  load)
    if [ -f "$COUNTER_FILE" ]; then
      if val=$(cat "$COUNTER_FILE" 2>/dev/null) && [ -n "$val" ]; thenit
        if echo "$val" | sudo tee "$COUNT_SYSFILE" >/dev/null 2>&1; then
          echo "Restored counter: $val"
        else
          echo "Error: Failed to write to $COUNT_SYSFILE" >&2
          exit 1
        fi
      else
        echo "Error: Invalid or empty value in $COUNTER_FILE" >&2
        exit 1
      fi
    else
      echo "Warning: $COUNTER_FILE not found, skipping load" >&2
    fi
    ;;
  save)
    if val=$(sudo cat "$COUNT_SYSFILE" 2>/dev/null) && [ -n "$val" ]; then
      sudo mkdir -p "$(dirname "$COUNTER_FILE")"
      if echo "$val" | sudo tee "$COUNTER_FILE" >/dev/null 2>&1; then
        echo "Saved counter: $val"
      else
        echo "Error: Failed to write to $COUNTER_FILE" >&2
        exit 1
      fi
    else
      echo "Error: Failed to read valid value from $COUNT_SYSFILE" >&2
      exit 1
    fi
    ;;
  *)
    echo "Usage: $0 {load|save}" >&2
    exit 1
    ;;
esac

