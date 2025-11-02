#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <pthread.h>
#include <sys/stat.h> 

#define namingServerIP "127.0.0.1"
#define clientNSPort 54321
pthread_t receiveThread;

struct ssDetails
{
    int ssport;
    char ssip[16];
};

void* connectToStorageServer(void* arg) {
    struct ssDetails* serverDetails = (struct ssDetails*)arg;

    int clSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clSocket < 0) {
        perror("Error creating Client TCP socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in serverAddress;
    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(serverDetails->ssport);
    serverAddress.sin_addr.s_addr = inet_addr(serverDetails->ssip);

    if (connect(clSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress)) < 0) {
        perror("Error connecting to Storage Server");
        close(clSocket);
        exit(EXIT_FAILURE);
    }
    
    char received_data[4096]; // Adjust the buffer size as needed
    memset(received_data, 0, sizeof(received_data));

    // Receive the data sent by the server
    if (recv(clSocket, received_data, sizeof(received_data), 0) < 0){
        perror("Error receiving data from server");
        exit(EXIT_FAILURE);
    }
    if(strcmp(received_data,"READ")==0){
        char received_data1[4096]; // Adjust the buffer size as needed
    memset(received_data1, 0, sizeof(received_data1));

    // Receive the data sent by the server
    if (recv(clSocket, received_data1, sizeof(received_data1), 0) < 0){
        perror("Error receiving data from server");
        exit(EXIT_FAILURE);
    }
    printf("%s\n",received_data1);
    }
    if(strcmp(received_data,"GETINFO")==0){
        char received_data2[4096]; // Adjust the buffer size as needed
    memset(received_data2, 0, sizeof(received_data2));

    // Receive the data sent by the server
    if (recv(clSocket, received_data2, sizeof(received_data2), 0) < 0){
        perror("Error receiving data from server");
        exit(EXIT_FAILURE);
    }
    printf("%s\n",received_data2);
    char lum[4096];
    int num;
    num=recv(clSocket,lum,sizeof(lum),0);
    lum[num]='\0';
    int p=atoi(lum);
    printf("size is %d\n",p);
    }

   // printf("Received data from Storage Server:\n%s\n", received_data);


    close(clSocket);
    return NULL;
}



int main() {
    int clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if(clientSocket < 0) {
        perror("Error creating Client TCP socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in namingServerAddress;
    memset(&namingServerAddress, 0, sizeof(namingServerAddress));

    namingServerAddress.sin_family = AF_INET;
    namingServerAddress.sin_port = htons(clientNSPort);
    namingServerAddress.sin_addr.s_addr = inet_addr(namingServerIP);

    if (connect(clientSocket, (struct sockaddr*)&namingServerAddress, sizeof(namingServerAddress)) < 0) {
        perror("Error connecting to Naming Server");
        close(clientSocket);
        exit(EXIT_FAILURE);
    }

    char stringtoserver[1024];
    bzero(stringtoserver, sizeof(stringtoserver));
    printf("Enter a string to send to Naming server:");
    fgets(stringtoserver, sizeof(stringtoserver), stdin);
    stringtoserver[strcspn(stringtoserver, "\n")] = '\0';

    if (send(clientSocket, stringtoserver, strlen(stringtoserver), 0) < 0){
        perror("Error sending data to server");
        exit(EXIT_FAILURE);
    }

  
    struct ssDetails s;

    if(recv(clientSocket, &s, sizeof(s), 0) < 0)
    {
        perror("Error in receiving data from client");
        exit(EXIT_FAILURE);
    }
    printf("%s %d\n", s.ssip, s.ssport);

    pthread_t connectionThread;
    if (pthread_create(&connectionThread, NULL, connectToStorageServer, (void*)&s) != 0) {
        perror("Error creating connection thread");
        exit(EXIT_FAILURE);
    }

    pthread_join(connectionThread, NULL);
    close(clientSocket);


    return 0;

}