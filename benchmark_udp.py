import socket
import time

# --- CONFIGURATION ---
UDP_IP = "192.168.1.61"  # Replace with your ESP32 IP
UDP_PORT = 8000
BUFFER_SIZE = 4096       # Max buffer for receiving
SEPARATOR = b"<<EOF>>"   # Must match ESP32 code
DONE_MSG = b"<<DONE>>"   # Must match ESP32 code
# ---------------------

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.settimeout(5)

print(f"--- STARTING BENCHMARK ---")
print(f"Target: {UDP_IP}:{UDP_PORT}")

# Send Trigger
sock.sendto(b"GET_IMAGES", (UDP_IP, UDP_PORT))

total_bytes_received = 0
total_start_time = time.time()

# Per-file stats
current_file_bytes = 0
current_file_start = time.time()
file_count = 1

print(f"{'FILE':<10} | {'SIZE (KB)':<10} | {'TIME (s)':<10} | {'SPEED (KB/s)':<15}")
print("-" * 55)

try:
    while True:
        try:
            data, addr = sock.recvfrom(BUFFER_SIZE)
            
            # Update counters (Count the protocol overhead as network usage)
            packet_len = len(data)
            total_bytes_received += packet_len
            current_file_bytes += packet_len

            # Check for End of File
            if SEPARATOR in data:
                duration = time.time() - current_file_start
                if duration == 0: duration = 0.001 # Prevent divide by zero
                
                # Calculate stats
                size_kb = current_file_bytes / 1024
                speed_kbs = size_kb / duration
                
                # Print row
                print(f"Img_{file_count:<6} | {size_kb:<10.2f} | {duration:<10.2f} | {speed_kbs:<15.2f}")
                
                # Reset for next file
                file_count += 1
                current_file_bytes = 0
                current_file_start = time.time()
                continue
            
            # Check for All Done
            if DONE_MSG in data:
                print("-" * 55)
                print("Benchmark Complete: All files received.")
                break

        except socket.timeout:
            print("\nTimeout: Transfer stopped or finished without DONE signal.")
            break

except KeyboardInterrupt:
    print("\nBenchmark cancelled by user.")

# --- FINAL REPORT ---
total_duration = time.time() - total_start_time
avg_speed = (total_bytes_received / 1024) / total_duration if total_duration > 0 else 0

print("\n=== SUMMARY ===")
print(f"Total Files   : {file_count - 1}")
print(f"Total Data    : {total_bytes_received / 1024:.2f} KB")
print(f"Total Time    : {total_duration:.2f} s")
print(f"Average Speed : {avg_speed:.2f} KB/s")
print("=================")

sock.close()