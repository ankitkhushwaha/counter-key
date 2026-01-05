#!/bin/bash

COUNT_SYSFILE=/sys/bus/platform/devices/counter__platform/counter
COUNTER_FILE=/var/local/sysfs_count/counter.txt

case "$1" in
  load)
    if [ -f "$COUNTER_FILE" ]; then
      val=$(cat "$COUNTER_FILE")
      echo "$val" | sudo tee "$COUNT_SYSFILE" >/dev/null
      echo "Restored counter: $val"
    fi
    ;;
  save)
    val=$(sudo cat "$COUNT_SYSFILE")
    sudo mkdir -p "$(dirname "$COUNTER_FILE")"
    echo "$val" | sudo tee "$COUNTER_FILE"
    echo "Saved counter: $val"
    ;;
esac