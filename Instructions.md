========================================
   DUCO-S1A Arduino Miner - Setup Guide
========================================

REQUIREMENTS:
- Arduino Uno, Nano, or Pro Mini
- USB cable
- Computer with Python 3 installed
- Internet connection

STEP 1: Upload Arduino Code
---------------------------
1. Open DUCO_AVR_Miner.ino in Arduino IDE
2. Select Tools → Board → Arduino Uno (or your board)
3. Select Tools → Port → (your Arduino port)
4. Click Upload (→) button

STEP 2: Configure Python Bridge
------------------------------
1. Open AVR_Miner.py in any text editor
2. Find this line:
   DUCO_USER = "YOUR_USERNAME_HERE"
3. Change to your Duino-Coin username:
   DUCO_USER = "MyUsername"

STEP 3: Run the Miner
--------------------
Windows:
   Double-click AVR_Miner.py

Mac/Linux:
   Open Terminal, type: python3 AVR_Miner.py

First time only: Python will auto-install required libraries.

TROUBLESHOOTING:
- Close Arduino Serial Monitor before running Python
- If port is busy, unplug/replug USB
- Check USB cable is data-capable (not just charging)

========================================