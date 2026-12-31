#include <arpa/inet.h>                  //Used for converting str to IP address
#include <iostream>                     
#include <netinet/in.h>                 //address structure
#include <sys/socket.h>                 //socket() functions
#include <unistd.h>                     //close()
#include <string.h>                     //strerror()
#include <cerrno>                       //Used for EINTR
#include <optional>                     //optional<T> data type that returns T or std::nullopt if invalid

// Header includes
#include "http/http_parser.h"
#include "http/http_response.h"
#include "http/http_status.h"
#include "http/mime_types.h"
#include "network/socket_io.h"

#include "filesys/path_resolver.h"
#include "filesys/file_handler.h"

#include "router/routing.h"


// Macro definitions    

// Data declarations

// Data definitions

// Function declarations


// Main

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0); // AF_INET decides if the socket is IPv4 or IPv6
    // IPv4 has 32bit address space, while IPv6 has 128bit address space.
    // SOCK_STREAM is a TCP socket, while SOCK_DGRAM is a UDP socket. 
    // Transport layer protocols are used to provide end-to-end communication between applications. 
    // TCP is a connection-oriented protocol that provides reliable data transfer, 
    // while UDP is a connectionless protocol that provides faster but less reliable data transfer.
    // It is less reliable because it does not guarantee that data packets arrive at destination, but it is still useful in the context of calls/games

    if (server_fd == -1) { // 
        std::cerr << "socket failed\n";
        return 1;
    }

    
    // Allow the reuse of a port that is in TIME_WAIT state, allows for quick restarts
    int opt = 1;

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
                &opt, sizeof(opt)) == -1) {
        perror("setsockopt failed");
        close(server_fd);
        return 1;
    }

    sockaddr_in address{}; //creates an address structure to hold the server's address information.
    //what does sockaddr_in contain? It contains the following fields:
    // sin_family: specifies the address family (AF_INET for IPv4)          2 bytes    
    // sin_port: specifies the port number                                  2 bytes  
    // sin_addr: specifies the IP address                                   4 bytes
    // sin_zero: padding to make the structure the same size as sockaddr    8 bytes
    
    address.sin_family = AF_INET;
    address.sin_port = htons(8080); // Host to network short
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // which is 127.0.0.1

    
    if (bind(server_fd, //server_fd is a file descriptor that represents the socket created earlier.
        // a file descriptor is something that represents an open file, socket, or other resource in the operating system.
             reinterpret_cast<sockaddr*>(&address), // converts address to a sockaddr pointer
             sizeof(address)) == -1) //If there is an error, we close the server
    {
        std::cerr << "bind failed\n";
        close(server_fd); // closes the socket file descriptor to free up system resources.
        return 1;
    }

    if (listen(server_fd, 10) == -1) { //10, requests a backlog of 10 connections, which means that the server can handle up to 10 incoming connections at once.
        std::cerr << "listen failed\n";
        close(server_fd);
        return 1;
    }

    
    std::cout << "Listening on 127.0.0.1:8080\n";
    

    sockaddr_in client_address{}; //creates another sockaddr_in structure
    socklen_t client_length = sizeof(client_address); 
    
    int client_fd = accept(server_fd, reinterpret_cast<sockaddr*>(&client_address), &client_length); //Two pass by pointer

    if(client_fd == -1) {
        std::cerr << "accept failed\n";
        close(server_fd);
        return 1;
    }

    std::cout << "Client connected\n";

    std::optional<std::string> raw_request = receive_request(client_fd);

    if (!raw_request.has_value()) {
        std::cerr << "receive_request failed\n";
        close(client_fd);
        close(server_fd);
        return 1;
    }

    std::optional<HTTPRequest> request = parse_request(*raw_request);
    if(!request.has_value()){
        std::cerr << "parse_request failed\n";
        close(client_fd);
        close(server_fd);
        return 1;
    }
    else{
        
        std::cout << "Parsed request: " << std::endl;
        std::cout << "Method: " << request->method << std::endl;
        std::cout << "Path: " << request->path << std::endl;
        std::cout << "Version: " << request->version << std::endl;

        std::string resolved_path = resolve_path(routing_path(request->path));
        if(resolved_path.empty()){
            std::cerr << "resolve_path failed\n";
            close(client_fd);
            close(server_fd);
            return 1;
        }
        else{
            std::cout << "Resolved path: " << resolved_path << std::endl;
        }

        std::string file_content = read_file(resolved_path);
        std::string content_type = get_mime_type(resolved_path);

        std::string response = build_response(HTTPStatus::OK, "Hello, World!\n" + file_content, content_type);

        send(client_fd, response.c_str(), response.length(), 0);
    }

/*
An HHTP request looks like this:
GET / HTTP/1.1
Host: 127.0.0.1:8080
User-Agent: curl/8.x
*/ //Accept: */* without */ //




    close(client_fd);
    close(server_fd);
    return 0;
}
