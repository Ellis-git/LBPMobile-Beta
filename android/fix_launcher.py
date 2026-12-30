#!/usr/bin/env python3
import subprocess
import base64
import os

# Read the launcher.json
with open('C:\\Users\\pc\\Desktop\\LBPMobile-androidfiles\\android\\launcher.json', 'rb') as f:
    content = f.read()

# Base64 encode it
encoded = base64.b64encode(content).decode()

# Write the encoded content to a temp file
with open('/tmp/launcher_b64.txt', 'w') as f:
    f.write(encoded)

print(f"Encoded launcher.json length: {len(encoded)}")
print("Done. Now use adb to decode and write to AVD.")

# Try to push and decode on device
apk_path = 'C:\\Users\\pc\\Desktop\\LBPMobile-androidfiles\\android\\launcher.json'
remote_path = '/data/local/tmp/launcher.json'
adb = 'C:\\Users\\pc\\AppData\\Local\\Android\\Sdk\\platform-tools\\adb.exe'

# Push the file
result = subprocess.run([adb, '-s', 'emulator-5554', 'push', apk_path, remote_path], 
                       capture_output=True, text=True)
print(f"Push result: {result.stdout} {result.stderr}")

# Try to decode and write to the game's files directory
# First, chmod the directory
result = subprocess.run([adb, '-s', 'emulator-5554', 'shell', 'run-as', 'com.lbpmobile.lbp3', 'chmod', '777', '/data/data/com.lbpmobile.lbp3/files/'],
                       capture_output=True, text=True)
print(f"Chmod result: {result.stdout} {result.stderr}")

# Write the file using run-as
# We need to decode base64 and write
decode_cmd = f'python3 -c "import base64; data=base64.b64decode(open(\'/tmp/launcher_b64.txt\').read()); open(\'/data/data/com.lbpmobile.lbp3/files/launcher.json\', \'wb\').write(data)"'
result = subprocess.run([adb, '-s', 'emulator-5554', 'shell', 'run-as', 'com.lbpmobile.lbp3', 'sh', '-c', decode_cmd],
                       capture_output=True, text=True)
print(f"Write result: {result.stdout} {result.stderr}")