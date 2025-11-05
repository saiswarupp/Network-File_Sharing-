import socket
import threading
import os
import sys

PORT = 8080
BUFFER_SIZE = 4096
PASSWORD = "secret123"
SERVER_DIR = "server_files/"

os.makedirs(SERVER_DIR, exist_ok=True)

def handle_client(client_socket):
    authenticated = False
    
    try:
        while True:
            
            command = client_socket.recv(BUFFER_SIZE).decode().strip()
            if not command:
                break
                
            print(f"Received: {command}")
            
            if command.startswith("AUTH"):
                password = command[5:]
                if password == PASSWORD:
                    authenticated = True
                    client_socket.send(b"SUCCESS Authentication successful")
                else:
                    client_socket.send(b"ERROR Invalid password")
                    
            elif command == "LIST":
                if not authenticated:
                    client_socket.send(b"ERROR Please authenticate first")
                    continue
                    
                files = os.listdir(SERVER_DIR)
                file_list = "Available files:\n" + "\n".join(f"  {f}" for f in files)
                client_socket.send(f"SUCCESS {file_list}".encode())
                
            elif command.startswith("DOWNLOAD"):
                if not authenticated:
                    client_socket.send(b"ERROR Please authenticate first")
                    continue
                    
                filename = command[9:]
                filepath = os.path.join(SERVER_DIR, filename)
                
                if os.path.exists(filepath):
                    with open(filepath, 'rb') as f:
                        data = f.read()
                    client_socket.send(f"SUCCESS FILE_SIZE {len(data)}".encode())
                    client_socket.send(data)
                else:
                    client_socket.send(b"ERROR File not found")
                    
            elif command == "QUIT":
                client_socket.send(b"SUCCESS Goodbye")
                break
                
    except Exception as e:
        print(f"Error: {e}")
    finally:
        client_socket.close()

def main():
    server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server.bind(('0.0.0.0', PORT))
    server.listen(5)
    print(f"Server started on port {PORT}")
    
    while True:
        client_socket, addr = server.accept()
        print(f"Connection from {addr}")
        client_thread = threading.Thread(target=handle_client, args=(client_socket,))
        client_thread.start()

if __name__ == "__main__":
    main()