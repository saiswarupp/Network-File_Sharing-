import socket
import os
import sys

PORT = 8080
BUFFER_SIZE = 4096

def send_command(sock, command):
    sock.send(command.encode())
    response = sock.recv(BUFFER_SIZE).decode()
    return response

def download_file(sock, filename):
    
    response = send_command(sock, f"DOWNLOAD {filename}")
    
    if "FILE_SIZE" in response:
        file_size = int(response.split()[-1])
        print(f"Downloading {filename} ({file_size} bytes)")
        
    
        with open(filename, 'wb') as file:
            received = 0
            while received < file_size:
                data = sock.recv(BUFFER_SIZE)
                if not data:
                    break
                file.write(data)
                received += len(data)
                progress = (received * 100) // file_size
                print(f"\rProgress: {progress}% [{received}/{file_size} bytes]", end='')
        
        print(f"\nDownload completed: {filename}")
    else:
        print(f"Download failed: {response}")

def upload_file(sock, filename):
    if not os.path.exists(filename):
        print(f"Error: File not found: {filename}")
        return
    

    file_size = os.path.getsize(filename)
    

    response = send_command(sock, f"UPLOAD {filename}")
    
    if "READY_FOR_UPLOAD" in response:
        print(f"Uploading {filename} ({file_size} bytes)")
        
    
        sock.send(f"FILE_SIZE {file_size}".encode())
        

        sent = 0
        with open(filename, 'rb') as file:
            while True:
                data = file.read(BUFFER_SIZE)
                if not data:
                    break
                sock.send(data)
                sent += len(data)
                progress = (sent * 100) // file_size
                print(f"\rProgress: {progress}% [{sent}/{file_size} bytes]", end='')
        
    
        final_response = sock.recv(BUFFER_SIZE).decode()
        print(f"\nUpload completed: {final_response}")
    else:
        print(f"Upload failed: {response}")

def main():
    server_ip = input("Enter server IP address: ")
    
    try:

        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.connect((server_ip, PORT))
        print(f"Connected to server {server_ip}:{PORT}")
        
        while True:
            print("\n=== File Sharing Client ===")
            print("1. Authenticate")
            print("2. List files on server")
            print("3. Download file")
            print("4. Upload file to server")
            print("5. Quit")
            
            choice = input("Choose option: ")
            
            if choice == "1":
                password = input("Enter password: ")
                response = send_command(sock, f"AUTH {password}")
                print(f"Server: {response}")
                
            elif choice == "2":
                response = send_command(sock, "LIST")
                print(f"Server:\n{response}")
                
            elif choice == "3":
                filename = input("Enter filename to download: ")
                download_file(sock, filename)
                
            elif choice == "4":
                filename = input("Enter filename to upload: ")
                upload_file(sock, filename)
                
            elif choice == "5":
                send_command(sock, "QUIT")
                print("Disconnecting from server...")
                break
                
            else:
                print("Invalid option. Please choose 1-5.")
                
    except Exception as e:
        print(f"Error: {e}")
    finally:
        try:
            sock.close()
        except:
            pass

if __name__ == "__main__":
    main()