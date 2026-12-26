import socket
import time

UDP_IP = "192.168.1.61" # Change to your ESP32 IP
UDP_PORT = 8000
SEPARATOR = b"<<EOF>>"
DONE_MSG = b"<<DONE>>"

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.settimeout(5) 

print(f"Requesting images from {UDP_IP}...")
sock.sendto(b"GET_IMAGES", (UDP_IP, UDP_PORT))

file_count = 1
current_file = open(f"image_{file_count}.jpg", "wb")
print(f"Receiving image_{file_count}.jpg...")

try:
    while True:
        try:
            data, addr = sock.recvfrom(2048) # Buffer size

            # Check if this packet is the "End of File" marker
            if SEPARATOR in data:
                # We found the separator! 
                # Note: In a perfect world, we'd split the packet if data 
                # came combined, but for UDP streaming, it usually arrives
                # as its own distinct packet because of the delays.
                
                print(f"Finished image_{file_count}.jpg")
                current_file.close()
                
                # Start the next file
                file_count += 1
                current_file = open(f"image_{file_count}.jpg", "wb")
                print(f"Receiving image_{file_count}.jpg...")
                continue
            
            # Check if everything is done
            if DONE_MSG in data:
                print("All files received!")
                break

            # Otherwise, just write data to the current file
            current_file.write(data)

        except socket.timeout:
            print("Timeout: No data received for 5 seconds.")
            break

except KeyboardInterrupt:
    print("Stopped by user.")

finally:
    if not current_file.closed:
        current_file.close()
    sock.close()
    