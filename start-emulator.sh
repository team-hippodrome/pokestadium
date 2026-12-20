#!/bin/bash
# Wrapper script to launch PJ64 emulator with the ROM
# Called by VS Code extension

EMULATOR="/Users/dplewis/Documents/GitHub/pj64-pokestadium-debug/build/bin/pj64-stadium"
ROM="/Users/dplewis/Documents/GitHub/michiiik-pokestadium/build/pokestadium-us.z64"
LOG="/tmp/pj64_launch.log"

echo "PJ64 Launcher Started at $(date)" > "$LOG"

# Kill any existing instance
echo "Killing existing PJ64 instances..." >> "$LOG"
ps aux | grep "pj64-stadium" | grep -v grep | awk '{print $2}' | while read pid; do
  if [ ! -z "$pid" ]; then
    kill -9 "$pid" 2>/dev/null || true
    echo "Killed PID $pid" >> "$LOG"
  fi
done

sleep 2

# Check if emulator exists
if [ ! -f "$EMULATOR" ]; then
  echo "ERROR: Emulator not found at $EMULATOR" >> "$LOG"
  cat "$LOG"
  exit 1
fi

if [ ! -f "$ROM" ]; then
  echo "ERROR: ROM not found at $ROM" >> "$LOG"
  cat "$LOG"
  exit 1
fi

# Launch emulator
echo "Launching: $EMULATOR $ROM --agent 9123" >> "$LOG"
"$EMULATOR" "$ROM" --agent 9123 >> "$LOG" 2>&1 &
EMULATOR_PID=$!
echo "Emulator PID: $EMULATOR_PID" >> "$LOG"

# Wait for it to start
echo "Waiting for port 9123..." >> "$LOG"
for i in {1..15}; do
  if python3 -c "import socket; s=socket.socket(); s.connect(('127.0.0.1', 9123)); s.close()" 2>/dev/null; then
    echo "SUCCESS: PJ64 started on port 9123" >> "$LOG"
    cat "$LOG"
    exit 0
  fi
  echo "Attempt $i/15: Waiting..." >> "$LOG"
  sleep 1
done

echo "FAILED: Port 9123 not responding after 15 seconds" >> "$LOG"
cat "$LOG"
exit 1
