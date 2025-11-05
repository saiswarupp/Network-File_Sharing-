// common.h
#ifndef COMMON_H
#define COMMON_H

#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <cstring>
#include <fstream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <thread>

namespace fs = std::filesystem;


const std::string CMD_AUTH = "AUTH";
const std::string CMD_LIST = "LIST";
const std::string CMD_DOWNLOAD = "DOWNLOAD";
const std::string CMD_UPLOAD = "UPLOAD";
const std::string CMD_QUIT = "QUIT";
const std::string CMD_SUCCESS = "SUCCESS";
const std::string CMD_ERROR = "ERROR";


const int PORT = 8080;
const int BUFFER_SIZE = 4096;

#endif