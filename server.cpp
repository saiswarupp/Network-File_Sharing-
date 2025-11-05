
#include "common.h"
#include <iostream>
#include <sstream>

class FileServer {
private:
    int server_fd;
    sockaddr_in address;
    const std::string SERVER_DIR = "server_files/";
    const std::string PASSWORD = "secret123"; 

public:
    FileServer() {
        
        fs::create_directory(SERVER_DIR);
    }

    bool startServer() {
        
        server_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (server_fd == 0) {
            std::cerr << "Socket creation failed\n";
            return false;
        }

    
        int opt = 1;
        if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
            std::cerr << "Setsockopt failed\n";
            return false;
        }

        
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = INADDR_ANY;
        address.sin_port = htons(PORT);

        
        if (bind(server_fd, (sockaddr*)&address, sizeof(address)) < 0) {
            std::cerr << "Bind failed\n";
            return false;
        }

        
        if (listen(server_fd, 3) < 0) {
            std::cerr << "Listen failed\n";
            return false;
        }

        std::cout << "Server started on port " << PORT << std::endl;
        std::cout << "Server files directory: " << SERVER_DIR << std::endl;
        std::cout << "Password for clients: " << PASSWORD << std::endl;
        return true;
    }

    void handleClient(int client_socket) {
        char buffer[BUFFER_SIZE] = {0};
        bool authenticated = false;

        while (true) {
            
            std::memset(buffer, 0, BUFFER_SIZE);
            int bytes_read = read(client_socket, buffer, BUFFER_SIZE);
            
            if (bytes_read <= 0) break;

            std::string command(buffer);
            std::cout << "Received from client: " << command << std::endl;

            
            if (command.find(CMD_AUTH) == 0) {
            
                std::string received_pass = command.substr(5); 
                if (received_pass == PASSWORD) {
                    authenticated = true;
                    sendResponse(client_socket, CMD_SUCCESS + " Authentication successful");
                } else {
                    sendResponse(client_socket, CMD_ERROR + " Invalid password");
                }
            }
            else if (command == CMD_LIST) {
                if (!authenticated) {
                    sendResponse(client_socket, CMD_ERROR + " Please authenticate first");
                    continue;
                }
                
                std::string file_list = "Available files:\n";
                try {
                    for (const auto& entry : fs::directory_iterator(SERVER_DIR)) {
                        if (entry.is_regular_file()) {
                            
                            auto file_size = entry.file_size();
                            file_list += "  " + entry.path().filename().string() + 
                                        " (" + std::to_string(file_size) + " bytes)\n";
                        }
                    }
                    if (file_list == "Available files:\n") {
                        file_list = "No files available on server";
                    }
                    sendResponse(client_socket, CMD_SUCCESS + " " + file_list);
                } catch (const fs::filesystem_error& e) {
                    sendResponse(client_socket, CMD_ERROR + " Cannot access server directory");
                }
            }
            else if (command.find(CMD_DOWNLOAD) == 0) {
                if (!authenticated) {
                    sendResponse(client_socket, CMD_ERROR + " Please authenticate first");
                    continue;
                }
                
                std::string filename = command.substr(9); 
                sendFileToClient(client_socket, filename);
            }
            else if (command.find(CMD_UPLOAD) == 0) {
                if (!authenticated) {
                    sendResponse(client_socket, CMD_ERROR + " Please authenticate first");
                    continue;
                }
            
                std::string filename = command.substr(7); 
                receiveFileFromClient(client_socket, filename);
            }
            else if (command == CMD_QUIT) {
                sendResponse(client_socket, CMD_SUCCESS + " Goodbye");
                break;
            }
            else {
                sendResponse(client_socket, CMD_ERROR + " Unknown command");
            }
        }

        close(client_socket);
        std::cout << "Client disconnected\n";
    }

    void sendFileToClient(int client_socket, const std::string& filename) {
        std::string filepath = SERVER_DIR + filename;
        
        if (!fs::exists(filepath)) {
            sendResponse(client_socket, CMD_ERROR + " File not found: " + filename);
            return;
        }

        
        std::ifstream file(filepath, std::ios::binary);
        if (!file.is_open()) {
            sendResponse(client_socket, CMD_ERROR + " Cannot open file: " + filename);
            return;
        }

        try {
            
            file.seekg(0, std::ios::end);
            size_t file_size = file.tellg();
            file.seekg(0, std::ios::beg);

            std::cout << "Sending file: " << filename << " (" << file_size << " bytes)" << std::endl;
            
        
            sendResponse(client_socket, CMD_SUCCESS + " FILE_SIZE " + std::to_string(file_size));

            
            char buffer[BUFFER_SIZE];
            size_t total_sent = 0;
            
            while (!file.eof()) {
                file.read(buffer, BUFFER_SIZE);
                std::streamsize bytes_read = file.gcount();
                if (bytes_read > 0) {
                    send(client_socket, buffer, bytes_read, 0);
                    total_sent += bytes_read;
                }
            }

            file.close();
            std::cout << "File sent successfully: " << filename << " (" << total_sent << " bytes)" << std::endl;
            
        } catch (const std::exception& e) {
            sendResponse(client_socket, CMD_ERROR + " Error reading file");
            file.close();
        }
    }

    void receiveFileFromClient(int client_socket, const std::string& filename) {
        std::string filepath = SERVER_DIR + filename;
        
        
        sendResponse(client_socket, CMD_SUCCESS + " READY_FOR_UPLOAD");
        
        
        char buffer[BUFFER_SIZE] = {0};
        int bytes_read = read(client_socket, buffer, BUFFER_SIZE);
        
        if (bytes_read <= 0) {
            sendResponse(client_socket, CMD_ERROR + " Upload failed");
            return;
        }
        
        std::string response(buffer);
        if (response.find("FILE_SIZE") == std::string::npos) {
            sendResponse(client_socket, CMD_ERROR + " Invalid upload request");
            return;
        }
        
        size_t file_size = std::stoul(response.substr(10));
        
        std::cout << "Receiving file: " << filename << " (" << file_size << " bytes)" << std::endl;
        
        
        std::ofstream file(filepath, std::ios::binary);
        if (!file.is_open()) {
            sendResponse(client_socket, CMD_ERROR + " Cannot create file");
            return;
        }
        
        size_t total_received = 0;
        while (total_received < file_size) {
            bytes_read = read(client_socket, buffer, BUFFER_SIZE);
            if (bytes_read <= 0) break;
            
            file.write(buffer, bytes_read);
            total_received += bytes_read;
            
            
            int progress = (total_received * 100 / file_size);
            std::cout << "\rProgress: " << progress << "% [" << total_received << "/" << file_size << " bytes]";
            std::cout.flush();
        }
        
        file.close();
        std::cout << "\nFile uploaded successfully: " << filename << std::endl;
        sendResponse(client_socket, CMD_SUCCESS + " Upload completed");
    }

    void sendResponse(int client_socket, const std::string& response) {
        send(client_socket, response.c_str(), response.length(), 0);
    }

    void run() {
        while (true) {
            std::cout << "\nWaiting for client connections...\n";
            
            
            int client_socket = accept(server_fd, nullptr, nullptr);
            if (client_socket < 0) {
                std::cerr << "Accept failed\n";
                continue;
            }

            std::cout << "New client connected!\n";
            
        
            handleClient(client_socket);
        }
    }
};

int main() {
    FileServer server;
    
    std::cout << "Starting File Sharing Server...\n";
    
    if (!server.startServer()) {
        std::cerr << "Failed to start server!\n";
        return 1;
    }

    server.run();
    return 0;
}