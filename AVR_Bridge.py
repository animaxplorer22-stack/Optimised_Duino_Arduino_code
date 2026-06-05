#!/usr/bin/env python3
"""
Duino-Coin AVR Miner Bridge - FULLY OPTIMIZED
                          v2.0 FINAL

FEATURES:
✓ Auto-installs pyserial if missing
✓ Robust serial handshake with PONG detection
✓ TCP message framing handling
✓ Debug output for protocol verification
✓ Flexible GOOD response detection
✓ Dynamic timeout based on difficulty

INSTRUCTIONS:
1. Install Python 3 from python.org
2. Edit DUCO_USER = "YOUR_USERNAME_HERE" below
3. Run: python AVR_Miner.py
"""

import sys
import subprocess

# ==================== AUTO-INSTALL PYSERIAL ====================
def install_package(package):
    """Automatically install missing pip packages"""
    try:
        subprocess.check_call([sys.executable, "-m", "pip", "install", package, "--quiet"])
        return True
    except:
        return False

try:
    import serial
    import serial.tools.list_ports
except ImportError:
    print("=" * 60)
    print("  'pyserial' library not found. Installing automatically...")
    print("=" * 60)
    if install_package('pyserial'):
        import serial
        import serial.tools.list_ports
        print("✅ pyserial installed successfully!")
    else:
        print("❌ Failed to install pyserial.")
        print("   Please run manually: pip install pyserial")
        sys.exit(1)

# ==================== CONFIGURATION ====================
# ⚠️ CHANGE THIS TO YOUR DUCO USERNAME! ⚠️
DUCO_USER = "YOUR_USERNAME_HERE"

# Optional settings (usually leave as is)
MINING_KEY = ""          # Leave empty unless you have a key
RIG_ID = "ArduinoUno"    # Name shown on dashboard
BAUDRATE = 115200        # Must match Arduino code
DEBUG = False            # Set to True to see raw network data
# =======================================================

SERVER = "server.duinocoin.com"
PORT = 2811
VERSION = "AVR_Miner_v2.0"

def debug_print(prefix, data):
    """Print debug output if enabled"""
    if DEBUG:
        if len(data) > 100:
            data = data[:100] + "..."
        print(f"{prefix} {repr(data)}")

def find_arduino():
    """Auto-detect connected Arduino"""
    ports = serial.tools.list_ports.comports()
    for port in ports:
        desc = port.description.lower()
        if "arduino" in desc or "usb serial" in desc or "ch340" in desc:
            return port.device
    return None

def recv_response(sock, timeout=10):
    """Read until newline - handles TCP streaming properly"""
    sock.settimeout(timeout)
    data = b""
    start = time.time()
    
    while time.time() - start < timeout:
        try:
            chunk = sock.recv(1)
            if chunk:
                data += chunk
                if data.endswith(b'\n'):
                    break
            else:
                time.sleep(0.01)
        except socket.timeout:
            break
    
    return data.decode().strip()

def calculate_timeout(difficulty):
    """Estimate mining time based on difficulty"""
    # Arduino Uno ~200 H/s, each nonce takes ~0.005 seconds
    estimated_seconds = (difficulty * 100) / 200
    return max(30, min(estimated_seconds, 120))

def connect_serial():
    """Connect to Arduino with robust handshake"""
    port = find_arduino()
    if not port:
        print("❌ No Arduino found!")
        print("   Check:")
        print("   1. USB cable connected?")
        print("   2. Arduino code uploaded?")
        print("   3. Correct board selected?")
        sys.exit(1)
    
    print(f"✅ Found Arduino on {port}")
    ser = serial.Serial(port, BAUDRATE, timeout=10)
    time.sleep(2)
    
    # Flush buffers
    ser.reset_input_buffer()
    ser.reset_output_buffer()
    
    # Send PING and look for PONG
    ser.write(b"PING\n")
    start = time.time()
    found_pong = False
    
    while time.time() - start < 5:
        if ser.in_waiting:
            line = ser.readline().decode().strip()
            if line == "PONG":
                found_pong = True
                break
    
    if not found_pong:
        print("❌ Arduino not responding!")
        print("   Check:")
        print("   1. Correct code uploaded?")
        print("   2. Baud rate matches (115200)?")
        print("   3. Close Serial Monitor if open")
        sys.exit(1)
    
    print("✅ Arduino ready!")
    return ser

def main():
    print("=" * 60)
    print("  🚀 Duino-Coin AVR Miner v2.0")
    print("=" * 60)
    print(f"👤 User: {DUCO_USER}")
    print(f"🖥️ Rig: {RIG_ID}")
    print(f"🐛 Debug: {'ON' if DEBUG else 'OFF'}")
    print("=" * 60)
    
    # Validate username
    if DUCO_USER == "YOUR_USERNAME_HERE":
        print("❌ ERROR: You forgot to change DUCO_USER!")
        print("   Open AVR_Miner.py and change:")
        print('   DUCO_USER = "YOUR_USERNAME_HERE"')
        print("   to your actual Duino-Coin username.")
        sys.exit(1)
    
    # Connect to Arduino
    arduino = connect_serial()
    
    # Connect to DUCO server
    import socket
    import time
    
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    
    try:
        sock.connect((SERVER, PORT))
    except Exception as e:
        print(f"❌ Cannot connect to {SERVER}:{PORT}")
        print(f"   Error: {e}")
        print("   Check your internet connection.")
        sys.exit(1)
    
    print(f"✅ Connected to {SERVER}:{PORT}")
    print("\n⛏️ Mining started! Waiting for shares...\n")
    
    accepted = 0
    rejected = 0
    
    try:
        while True:
            # Request job using AVR keyword
            if MINING_KEY:
                job_request = f"JOB,{DUCO_USER},AVR,{MINING_KEY}\n"
            else:
                job_request = f"JOB,{DUCO_USER},AVR,\n"
            
            debug_print("→ JOB:", job_request.strip())
            sock.send(job_request.encode())
            
            # Receive job response
            job_data = recv_response(sock, 10)
            
            if not job_data:
                print("❌ No job received, retrying...")
                time.sleep(5)
                continue
            
            debug_print("← JOB:", job_data)
            
            # Parse response
            parts = job_data.split(',')
            if len(parts) >= 3:
                last_hash = parts[0]
                expected = parts[1]
                difficulty = parts[2]
                
                print(f"📡 Job: diff={difficulty}, target={expected[:16]}...")
                
                # Send job to Arduino
                arduino_cmd = f"JOB,{last_hash},{expected},{difficulty}\n"
                arduino.write(arduino_cmd.encode())
                
                # Wait for result with dynamic timeout
                timeout = calculate_timeout(int(difficulty))
                result = ""
                start = time.time()
                
                while time.time() - start < timeout:
                    if arduino.in_waiting:
                        result = arduino.readline().decode().strip()
                        debug_print("← Arduino:", result)
                        break
                    time.sleep(0.01)
                
                if result.startswith("FOUND"):
                    nonce = result.split(',')[1]
                    
                    # Submit share
                    share_request = f"{nonce},0,{VERSION},{RIG_ID}\n"
                    debug_print("→ SHARE:", share_request.strip())
                    sock.send(share_request.encode())
                    
                    # Get server response
                    response = recv_response(sock, 10)
                    debug_print("← RESPONSE:", response)
                    
                    # Flexible GOOD detection
                    if response.startswith("GOOD"):
                        accepted += 1
                        print(f"✅ ACCEPTED! (A:{accepted} R:{rejected})")
                    else:
                        rejected += 1
                        print(f"❌ REJECTED: {response}")
                        
                elif result == "NONCE_NOT_FOUND":
                    print("⏳ No nonce found, requesting new job...")
                elif result:
                    print(f"⚠️ Unknown: {result}")
                    
            else:
                print(f"⚠️ Malformed job: {job_data}")
                
    except KeyboardInterrupt:
        print("\n" + "=" * 60)
        print(f"🛑 Mining stopped")
        print(f"📊 Final stats - Accepted: {accepted}, Rejected: {rejected}")
        print("=" * 60)
    except Exception as e:
        print(f"❌ Error: {e}")
    finally:
        arduino.close()
        sock.close()

if __name__ == "__main__":
    import socket
    import time
    main()