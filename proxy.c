#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#include <errno.h>
#define PORT 60001
int main(int argc, char *argv[])
{

    int socket_desc, client_sock, c, read_size, recv_size;
    struct sockaddr_in server, client;
    char client_message[20000];
    socket_desc = socket(AF_INET, SOCK_STREAM, 0);

    printf("Sockets created\n");

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(socket_desc, (struct sockaddr *)&server, sizeof(server)) < 0)
    {

        perror("bind failed. Error");
        return 1;
    }
    printf("bind completed \n");

    c = sizeof(struct sockaddr_in);

    listen(socket_desc, 1);

    printf("Waiting for incoming connections...\n");
while (1){
    client_sock = accept(socket_desc, (struct sockaddr *)&client, (socklen_t *)&c);
    // if successful, client is filled in with address of connecting socket
    if (client_sock < 0)
    {
        perror("accept failed");
        return 1;
    }

    printf("Connection accepted!\n");

    //Receive a message from client(curl)
    recv_size = recv(client_sock, client_message, sizeof(client_message), 0);
    printf("Received message: \n%s\n", client_message);

    // Parse the HTTP request to extract the host and port without using external libraries  
    // GET http://149.165.173.252:8000/ping HTTP/1.1
    // Host: 149.165.173.252:8000
    // User-Agent: curl/8.5.0
    // Accept: */*
    // Proxy-Connection: Keep-Alive

    // Convert to 

    //  GET /ping HTTP/1.1
    //  Host: 149.165.173.252:8000
    //  Connection: Close
    //  User-Agent: curl/8.7.1
    //  Accept: */*
    // Steps
    // 1. Extract the first line to get method, url, protocol
    // 2. From url extract the host and port
    // 3. Reconstruct the request line to have only the method and the protocol
    // 4. Remove Proxy-Connection header and add Connection: Close header

    // Get the first line
    char* hoststart = strstr( client_message, "http://")+7;
    char *colon = strchr(hoststart, ':');
    int host_len = colon - hoststart;
    char host[256];
    memcpy(host, hoststart, host_len);

    // End host with null terminator
    host[host_len] = '\0';

    // Port
    char *portstart = colon + 1;
    char *slash = strchr(portstart, '/');
    int port_len = slash - portstart;
    char port[10];
    memcpy(port, portstart, port_len);
    port[port_len] = '\0';
    
    // Remove http://host:port from the first line
    char *first_line_end = strstr(client_message, "\r\n");
    memmove(hoststart - 7, slash, strlen(slash) + 1);

    // Add Connection: Close header
    char *connection_header = "Connection: Close\r\n";
    char *host_header_end = strstr(client_message, "\r\n") + 2;
    memmove(host_header_end + strlen(connection_header), host_header_end, strlen(host_header_end) + 1);
    memcpy(host_header_end, connection_header, strlen(connection_header));

    // Remove Proxy-Connection header
    char *proxy_conn_start = strstr(client_message, "Proxy-Connection:");
    char *proxy_conn_end = strstr(proxy_conn_start, "\r\n") + 2;
    memmove(proxy_conn_start, proxy_conn_end, strlen(proxy_conn_end) + 1);

    printf("Outgoing message: \n%s\n", client_message);


    // Send the get request to the target server
    struct sockaddr_in target_server, proxy_addr;
    target_server.sin_family = AF_INET;
    target_server.sin_port = htons(atoi(port));
    target_server.sin_addr.s_addr = inet_addr(host);

    int target_sock = socket(AF_INET, SOCK_STREAM, 0);

    // Connect to the target server using the proxy
    if (connect(target_sock, (struct sockaddr *)&target_server, sizeof(target_server)) < 0)
    {
        perror("connect failed. Error");
        return 1;
    }
    printf("Connected to target server\n");

    // Send the get request to the target server
    send(target_sock, client_message, strlen(client_message), 0);

    // Receive the response from the target server
    char server_response[8192];
    while ((recv_size = recv(target_sock, server_response, sizeof(server_response), 0)) > 0) {
        send(client_sock, server_response, recv_size, 0);
    };

    // Clean up
    close(target_sock);
    close(client_sock);
}
    close(socket_desc);
    return 0;
}
