
#include "common.h"
#include <iostream>
#include <arpa/inet.h>

class FileClient {
private:
    int sock;
    sockaddr_in serv_addr;
    bool connected = false;

public:
    bool connectToServer(const std::string& server_ip) {
        
        sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) {
            std::cerr << "Socket creation error\n";
            return false;
        }

    
        serv_addr.sin_family = AF_INET;
        serv_addr.sin_port = htons(PORT);

        
        if (inet_pton(AF_INET, server_ip.c_str(), &serv_addr.sin_addr) <= 0) {
            std::cerr << "Invalid address: " << server_ip << "\n";
            return false;
        }

        
        std::cout << "Connecting to " << server_ip << ":" << PORT << "...\n";
        if (connect(sock, (sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
            std::cerr << "Connection failed! Make sure:\n";
            std::cerr << "1. Server is running on " << server_ip << "\n";
            std::cerr << "2. Firewall allows port " << PORT << "\n";
            std::cerr << "3. Both devices are on same network\n";
            return false;
        }

        connected = true;
        std::cout << "Connected to server " << server_ip << ":" << PORT << std::endl;
        return true;
    }

    std::string sendCommand(const std::string& command) {
        if (!connected) {
            return "Not connected to server";
        }

    
        send(sock, command.c_str(), command.length(), 0);

        
        char buffer[BUFFER_SIZE] = {0};
        int bytes_read = read(sock, buffer, BUFFER_SIZE);
        
        if (bytes_read > 0) {
            return std::string(buffer, bytes_read);
        }
        return "No response from server";
    }

    void downloadFile(const std::string& filename) {
        std::string response = sendCommand(CMD_DOWNLOAD + " " + filename);
        
        if (response.find(CMD_SUCCESS) == 0 && response.find("FILE_SIZE") != std::string::npos) {
            size_t file_size = std::stoul(response.substr(response.find_last_of(" ") + 1));
            
            std::cout << "Downloading " << filename << " (" << file_size << " bytes)" << std::endl;
            
            std::ofstream file(filename, std::ios::binary);
            if (!file.is_open()) {
                std::cout << "Error: Cannot create file " << filename << std::endl;
                return;
            }

            char buffer[BUFFER_SIZE];
            size_t total_received = 0;
            
            while (total_received < file_size) {
                int bytes_received = read(sock, buffer, BUFFER_SIZE);
                if (bytes_received <= 0) break;
                
                file.write(buffer, bytes_received);
                total_received += bytes_received;
                
                int progress = (total_received * 100 / file_size);
                std::cout << "\rProgress: " << progress << "% [";
                for (int i = 0; i < 50; i++) {
                    if (i < progress / 2) std::cout << "=";
                    else std::cout << " ";
                }
                std::cout << "] " << total_received << "/" << file_size << " bytes";
                std::cout.flush();
            }
            
            file.close();
            std::cout << "\nDownload completed: " << filename << std::endl;
        } else {
            std::cout << "Download failed: " << response << std::endl;
        }
    }

    void uploadFile(const std::string& filename) {
        if (!fs::exists(filename)) {
            std::cout << "Error: File not found: " << filename << std::endl;
            return;
        }
        
        std::ifstream file(filename, std::ios::binary | std::ios::ate);
        size_t file_size = file.tellg();
        file.close();
        
        std::string response = sendCommand(CMD_UPLOAD + " " + filename);
        
        if (response.find(CMD_SUCCESS) == 0 && response.find("READY_FOR_UPLOAD") != std::string::npos) {
            std::cout << "Uploading " << filename << " (" << file_size << " bytes)" << std::endl;
            
            std::string size_msg = "FILE_SIZE " + std::to_string(file_size);
            send(sock, size_msg.c_str(), size_msg.length(), 0);
            
            usleep(100000);
            
            std::ifstream file_stream(filename, std::ios::binary);
            char buffer[BUFFER_SIZE];
            size_t total_sent = 0;
            
            while (!file_stream.eof()) {
                file_stream.read(buffer, BUFFER_SIZE);
                std::streamsize bytes_read = file_stream.gcount();
                if (bytes_read > 0) {
                    send(sock, buffer, bytes_read, 0);
                    total_sent += bytes_read;
                    
                    int progress = (total_sent * 100 / file_size);
                    std::cout << "\rProgress: " << progress << "% [";
                    for (int i = 0; i < 50; i++) {
                        if (i < progress / 2) std::cout << "=";
                        else std::cout << " ";
                    }
                    std::cout << "] " << total_sent << "/" << file_size << " bytes";
                    std::cout.flush();
                }
            }
            
            file_stream.close();
            
            char final_buffer[BUFFER_SIZE] = {0};
            read(sock, final_buffer, BUFFER_SIZE);
            std::cout << "\nUpload completed: " << final_buffer << std::endl;
        } else {
            std::cout << "Upload failed: " << response << std::endl;
        }
    }

    void showMenu() {
        std::cout << "\n=== File Sharing Client ===\n";
        std::cout << "1. Authenticate\n";
        std::cout << "2. List files on server\n";
        std::cout << "3. Download file\n";
        std::cout << "4. Upload file to server\n";
        std::cout << "5. Quit\n";
        std::cout << "Choose option: ";
    }

    void run() {
        std::string server_ip;
        std::cout << "Enter server IP address: ";
        std::cin >> server_ip;
        std::cin.ignore(); 
        
        std::cout << "File Sharing Client Starting...\n";
        if (!connectToServer(server_ip)) {
            std::cout << "Failed to connect to server. Exiting.\n";
            return;
        }

        int choice;
        std::string input;

        while (true) {
            showMenu();
            std::cin >> choice;
            std::cin.ignore();

            switch (choice) {
                case 1: {
                    std::cout << "Enter password: ";
                    std::getline(std::cin, input);
                    std::string response = sendCommand(CMD_AUTH + " " + input);
                    std::cout << "Server response: " << response << std::endl;
                    break;
                }
                case 2: {
                    std::string response = sendCommand(CMD_LIST);
                    std::cout << "Server response:\n" << response << std::endl;
                    break;
                }
                case 3: {
                    std::cout << "Enter filename to download: ";
                    std::getline(std::cin, input);
                    downloadFile(input);
                    break;
                }
                case 4: {
                    std::cout << "Enter filename to upload: ";
                    std::getline(std::cin, input);
                    uploadFile(input);
                    break;
                }
                case 5: {
                    sendCommand(CMD_QUIT);
                    std::cout << "Disconnecting from server...\n";
                    connected = false;
                    close(sock);
                    return;
                }
                default:
                    std::cout << "Invalid option. Please choose 1-5.\n";
            }
        }
    }
};

int main() {
    FileClient client;
    client.run();
    return 0;
}