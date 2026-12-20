#!/bin/bash
# Wrapper to launch DAP and capture all output to a log file

LOG_FILE="/tmp/pj64-dap.log"

echo "==================== DAP START ====================" >> "$LOG_FILE"
echo "Time: $(date)" >> "$LOG_FILE"
echo "Arguments: $@" >> "$LOG_FILE"
echo "" >> "$LOG_FILE"

# Launch the DAP and redirect all output to both log file and stdout
python3 /Users/dplewis/Documents/GitHub/michiiik-pokestadium/pj64-dap.py 2>&1 | tee -a "$LOG_FILE"

echo "" >> "$LOG_FILE"
echo "==================== DAP END ====================" >> "$LOG_FILE"
