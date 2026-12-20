#!/usr/bin/env python3
"""
Wrapper for DAP that logs all output to a file for debugging
"""
import subprocess
import sys
import os

LOG_FILE = "/tmp/pj64-dap.log"

with open(LOG_FILE, "a") as log:
    log.write("\n" + "="*50 + "\n")
    log.write(f"DAP started at: {__import__('datetime').datetime.now()}\n")
    log.write(f"Python: {sys.executable}\n")
    log.write(f"CWD: {os.getcwd()}\n")
    log.write("="*50 + "\n")
    log.flush()
    
    # Launch actual DAP
    dap_script = "/Users/dplewis/Documents/GitHub/michiiik-pokestadium/pj64-dap.py"
    
    try:
        proc = subprocess.Popen(
            [sys.executable, dap_script],
            stdin=sys.stdin,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            bufsize=1
        )
        
        # Read from both stdout and stderr and write to both log and stdout
        import threading
        
        def copy_stream(src, dst, log_file):
            for line in iter(src.readline, ''):
                if line:
                    dst.write(line)
                    dst.flush()
                    log_file.write(line)
                    log_file.flush()
        
        # Start threads to copy output
        t_out = threading.Thread(target=copy_stream, args=(proc.stdout, sys.stdout, log))
        t_err = threading.Thread(target=copy_stream, args=(proc.stderr, sys.stderr, log))
        t_out.daemon = True
        t_err.daemon = True
        t_out.start()
        t_err.start()
        
        # Wait for process
        proc.wait()
        sys.exit(proc.returncode)
    
    except Exception as e:
        log.write(f"ERROR: {e}\n")
        log.write(f"Could not launch {dap_script}\n")
        raise
