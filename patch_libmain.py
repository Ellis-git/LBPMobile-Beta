#!/usr/bin/env python3
import sys

# Read the binary
with open('out/android/gpu/libmain.so', 'rb') as f:
    data = bytearray(f.read())

# Search for 'main' as a function name pattern
# In ELF, function names are in the .dynstr section or symbol table
# Let's search for the ASCII string 'main' followed by null or whitespace
# and replace it with 'SDL_main'

# Find all occurrences of 'main' in the binary data
main_bytes = b'main'
SDL_main_bytes = b'SDL_main'

indices = []
start = 0
while True:
    idx = data.find(main_bytes, start)
    if idx == -1:
        break
    indices.append(idx)
    start = idx + 1

print(f"Found 'main' at {len(indices)} positions: {indices}")

# Try to replace the first occurrence that looks like a function name
# In the binary, 'main' might appear in strings or as actual symbol names
# Let's check the context around each occurrence
for idx in indices:
    # Check if 'main' is followed by null byte (common in C strings)
    if idx + 4 < len(data) and data[idx+4:idx+5] == b'\x00':
        print(f"  Position {idx}: 'main' followed by null byte (likely a C string)")
    # Check if 'main' is followed by a space or parenthesis
    if idx + 4 < len(data) and data[idx+4:idx+5] in (b' ', b'(', b')', b'{', b';'):
        print(f"  Position {idx}: 'main' followed by '{data[idx+4:idx+5]}'")
    # Print surrounding bytes
    context = data[max(0,idx-4):idx+8]
    print(f"  Position {idx}: context = {context.hex()}")

# Try a simple replacement: replace first 'main' with 'SDL_main'
# But we need to pad since SDL_main is longer
if indices:
    idx = indices[0]
    # Check if we have enough room after 'main' to add 'SDL_'
    # We'll replace 'main' with 'SDL_main' by shifting bytes
    # First, let's just try replacing the bytes directly
    replacement = b'SDL_main'
    if len(replacement) <= len(main_bytes) + 4:  # some extra space
        # Pad the replacement to be exactly 4 bytes (same as 'main')
        # This is hacky but might work if the symbol table references by offset
        padded = replacement[:4]  # take first 4 bytes = 'SDL_'
        print(f"Trying to replace 'main' at {idx} with 'SDL_' (padded to 4 bytes)")
        data[idx:idx+4] = padded
        
        with open('out/android/gpu/libmain_patched.so', 'wb') as f:
            f.write(data)
        print("Patched binary written to out/android/gpu/libmain_patched.so")
    else:
        print("Cannot simply replace - SDL_main is longer than main")
