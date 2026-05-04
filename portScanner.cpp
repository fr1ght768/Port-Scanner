#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <vector>
#include <mutex>
#include <thread>


std::mutex cout_mutex;

void scan_port(std::string ip, int port){
    SOCKET Socket = socket(AF_INET, SOCK_STREAM, 0);
    if(Socket == INVALID_SOCKET) return;

    unsigned long mode = 1;
    ioctlsocket(Socket, FIONBIO, &mode);

    timeval timeout;
    timeout.tv_sec = 1;
    timeout.tv_usec = 0;
    setsockopt(Socket, SOL_SOCKET, SO_SNDTIMEO, (const char*) &timeout, sizeof(timeout));

    sockaddr_in service;
    service.sin_family = AF_INET;
    service.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &service.sin_addr);

    connect(Socket, (sockaddr*) &service, sizeof(service));
    fd_set writefds;
    fd_set exceptfds;

    FD_ZERO(&writefds);   
    FD_ZERO(&exceptfds);  

    FD_SET(Socket, &writefds); 
    FD_SET(Socket, &exceptfds);

    int res = select(0, NULL, &writefds, &exceptfds, &timeout);

    if (res > 0) {
        int error = 0;
        int len = sizeof(error);
        if (FD_ISSET(Socket, &writefds) && !FD_ISSET(Socket, &exceptfds)) {
            if (getsockopt(Socket, SOL_SOCKET, SO_ERROR, (char*) &error, &len) == 0){
                if(error == 0){
                    std::lock_guard<std::mutex> lock(cout_mutex);
                    std::cout << "Open port: " << port << std::endl;
                }
                
            }
        }
    }
        
        closesocket(Socket);
}

int main(){
    WSADATA wsaData;
    int start_port, end_port;
    if(WSAStartup(MAKEWORD(2, 2), &wsaData) == 0){
        std::cout << "Init was succesfull!" << std::endl;
    } else {
        std::cout << "Init was not succesfull!" << std::endl;
    }
    std::string ip; 
    std::cout << "Enter an ip address: ";
    std::cin >> ip;

    std::cout << "Enter starting port: ";
    std::cin >> start_port;

    std::cout << "Enter ending port: ";
    std::cin >> end_port;

    std::vector<std::thread> threads;

    std::cout << "Looking for open ports ..." << std::endl;

    for(int port = start_port; port <= end_port; port++){
        threads.emplace_back(scan_port, ip, port);

        if(threads.size() >= 50){
            for(auto& th: threads) th.join();
            threads.clear();
        }
    }

    for(auto& th : threads) th.join();
    
    WSACleanup();
    std::cout << "Scanning Finished!" << std::endl;
    system("pause");
    return 0;
}