#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <pthread.h>

#define namingServerPort 12345
#define clientNSPort 54321
#define namingServerIP "127.0.0.1"
#define maxStorageServers 10000

struct StorageServer
{
    char ip[16];
    int nmPort;
    int clientPort;
    char accessiblePaths[4096];
};

struct RegisteredStorageServer
{
    int serverID;
    char ip[16];
    int nmPort;
    int clientPort;
    char **accessiblePaths;
    int numofapaths;
};

struct Acknowledgment
{
    int success;
    char command[256];
    char filepath[1024];
};

struct ssDetails
{
    int ssport;
    char ssip[16];
};

struct RegisteredStorageServer regss[maxStorageServers];
int storageServerCount = 1;
pthread_t clientThread, storageThread;
struct Acknowledgment toc;

int searchStorageServer(char *path)
{
    int found = 0;
    for (int i = 1; i < storageServerCount; i++)
    {
        for (int j = 0; j < regss[i].numofapaths; j++)
        {
            if (strcmp(path, regss[i].accessiblePaths[j]) == 0)
            {
                found = 1;
                printf("Path found on Storage Server %d\n", i);
                break;
            }
        }
        if (found == 1)
        {
            return i;
            break;
        }
    }
    return -1;
}

void sendToStorageServer(char *str, int ssnum)
{
    int nmssnew = socket(AF_INET, SOCK_STREAM, 0);
    struct Acknowledgment ack;
    if (nmssnew < 0)
    {
        perror("Error creating Naming Server TCP socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in storageServerAddress;
    memset(&storageServerAddress, 0, sizeof(storageServerAddress));
    storageServerAddress.sin_family = AF_INET;
    storageServerAddress.sin_port = htons(regss[ssnum].nmPort);
    storageServerAddress.sin_addr.s_addr = inet_addr(regss[ssnum].ip);

    if (connect(nmssnew, (struct sockaddr *)&storageServerAddress, sizeof(storageServerAddress)) < 0)
    {
        perror("Error connecting to Storage Server");
        close(nmssnew);
        exit(EXIT_FAILURE);
    }

    if (send(nmssnew, str, 1024, 0) < 0)
    {
        perror("Error sending data to Storage Server");
        exit(EXIT_FAILURE);
    }

    if (recv(nmssnew, &ack, sizeof(ack), 0) < 0)
    {
        perror("Error receiving data from Storage Server");
        exit(EXIT_FAILURE);
    }
    printf("%d %s %s\n", ack.success, ack.command, ack.filepath);

    strcpy(toc.command, ack.command);
    toc.success = ack.success;
    strcpy(toc.filepath, ack.filepath);
    if (strcmp(ack.command, "CREATE") == 0)
    {
        if (ack.success == 1)
        {
            int serverID;
            char path_to_search[1024];
            strcpy(path_to_search, ack.filepath);
            char *last_slash = strrchr(path_to_search, '/');
            if (last_slash != NULL)
            {
                *last_slash = '\0';
                serverID = searchStorageServer(path_to_search);
            }
            if (serverID != -1)
            {
                regss[serverID].accessiblePaths = realloc(regss[serverID].accessiblePaths, (regss[serverID].numofapaths + 1) * sizeof(char *));
                regss[serverID].accessiblePaths[regss[serverID].numofapaths] = malloc(strlen(ack.filepath) + 1);
                strcpy(regss[serverID].accessiblePaths[regss[serverID].numofapaths], ack.filepath);
                regss[serverID].numofapaths++;
                printf("Added new accessible path: %s\n", ack.filepath);
            }
            else
            {
                fprintf(stderr, "Path is not accessible in any Storage server\n");
            }
        }
    }

    if (strcmp(ack.command, "DELETE") == 0)
    {
        if (ack.success == 1)
        {
            int serverID = searchStorageServer(ack.filepath);
            if (serverID != -1)
            {
                int pathIndex = -1;
                for (int i = 0; i < regss[serverID].numofapaths; i++)
                {
                    if (strcmp(regss[serverID].accessiblePaths[i], ack.filepath) == 0)
                    {
                        pathIndex = i;
                        break;
                    }
                }
                if (pathIndex != -1)
                {
                    free(regss[serverID].accessiblePaths[pathIndex]);
                    for (int i = pathIndex; i < regss[serverID].numofapaths - 1; i++)
                    {
                        regss[serverID].accessiblePaths[i] = regss[serverID].accessiblePaths[i + 1];
                    }
                    regss[serverID].numofapaths--;
                    printf("Deleted accessible path: %s\n", ack.filepath);
                }
                else
                {
                    fprintf(stderr, "Path not found in accessible paths of Storage server\n");
                }
            }
            else
            {
                fprintf(stderr, "Path is not accessible in any Storage server\n");
            }
        }
    }


    close(nmssnew);
}

void *clientConnectionHandler(void *arg)
{
    char stringfromclient[1024];
    char clientcopy[1024];
    char clientcopy1[1024];
    int tokencount;

    int nscSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (nscSocket < 0)
    {
        perror("Error creating TCP socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in clientAddress;
    memset(&clientAddress, 0, sizeof(clientAddress));
    clientAddress.sin_family = AF_INET;
    clientAddress.sin_port = htons(clientNSPort);
    clientAddress.sin_addr.s_addr = inet_addr(namingServerIP);

    if (bind(nscSocket, (struct sockaddr *)&clientAddress, sizeof(clientAddress)) < 0)
    {
        perror("Error binding Naming Server client socket");
        close(nscSocket);
        exit(EXIT_FAILURE);
    }

    if (listen(nscSocket, SOMAXCONN) < 0)
    {
        perror("Error listening on Naming Server client socket");
        close(nscSocket);
        exit(EXIT_FAILURE);
    }

    printf("Naming Server initialized and listening for Clients on port %d\n", clientNSPort);

    while (1)
    {
        int clientSocket = accept(nscSocket, NULL, NULL);
        if (clientSocket < 0)
        {
            perror("Error accepting Client connection");
            continue;
        }

        bzero(stringfromclient, sizeof(stringfromclient));
        if (recv(clientSocket, stringfromclient, sizeof(stringfromclient), 0) < 0)
        {
            perror("Error receiving data from Client");
            continue;
        }

        strcpy(clientcopy, stringfromclient);
        strcpy(clientcopy1, stringfromclient);
        char **clienttokens = NULL;
        tokencount = 0;

        printf("From Client - %s\n", stringfromclient);

        char *token = strtok(clientcopy, " ");
        while (token != NULL)
        {
            clienttokens = realloc(clienttokens, (tokencount + 1) * sizeof(char *));
            clienttokens[tokencount] = malloc(strlen(token) + 1);
            strcpy(clienttokens[tokencount], token);
            tokencount++;
            token = strtok(NULL, " ");
        }

        if (strcmp(clienttokens[0], "CREATE") == 0)
        {
            char path_to_search[1024];
            strcpy(path_to_search, clienttokens[1]);
            char *last_slash = strrchr(path_to_search, '/');
            if (last_slash != NULL)
            {
                *last_slash = '\0';
                printf("Path before the last slash: %s\n", path_to_search);
                int serverid = searchStorageServer(path_to_search);
                if (serverid != -1)
                {
                    sendToStorageServer(clientcopy1, serverid);
                }
                else
                {
                    fprintf(stderr, "Parent path is not accessible in any of the Storage server\n");
                }
            }
            send(clientSocket, &toc, sizeof(toc), 0);
        }
        else if (strcmp(clienttokens[0], "DELETE") == 0)
        {
            char path_to_search[1024];
            strcpy(path_to_search, clienttokens[1]);
            int serverid = searchStorageServer(path_to_search);
            if (serverid != -1)
            {
                sendToStorageServer(clientcopy1, serverid);
            }
            else
            {
                fprintf(stderr, "Path is not accessible in any of the Storage server\n");
            }
            send(clientSocket, &toc, sizeof(toc), 0);
        }
        else if (strcmp(clienttokens[0], "READ") == 0)
        {
            struct ssDetails s;
            char path_to_search[1024];
            strcpy(path_to_search, clienttokens[1]);
            int serverid = searchStorageServer(path_to_search);
            if (serverid != -1)
            {
                sendToStorageServer(clientcopy1, serverid);
                strcpy(s.ssip, regss[serverid].ip);
                s.ssport = regss[serverid].clientPort;
            }
            else
            {
                fprintf(stderr, "Path is not accessible in any of the Storage server\n");
            }
        }
        else if (strcmp(clienttokens[0], "WRITE") == 0)
        {
            struct ssDetails s;
            char path_to_search[1024];
            strcpy(path_to_search, clienttokens[1]);
            int serverid = searchStorageServer(path_to_search);
            if (serverid != -1)
            {
                sendToStorageServer(clientcopy1, serverid);
            }
            else
            {
                fprintf(stderr, "Path is not accessible in any of the Storage server\n");
            }
            send(clientSocket, &toc, sizeof(toc), 0);
        }
        else if (strcmp(clienttokens[0], "GETINFO") == 0)
        {
            struct ssDetails s;
            char path_to_search[1024];
            strcpy(path_to_search, clienttokens[1]);
            int serverid = searchStorageServer(path_to_search);
            if (serverid != -1)
            {
                sendToStorageServer(clientcopy1, serverid);
                strcpy(s.ssip, regss[serverid].ip);
                s.ssport = regss[serverid].clientPort;
            }
            else
            {
                fprintf(stderr, "Path is not accessible in any of the Storage server\n");
            }
        }

        close(clientSocket);
    }

    return NULL;
}

void *storageServerConnectionHandler(void *arg)
{
    int namingServerSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (namingServerSocket < 0)
    {
        perror("Error creating TCP socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in namingServerAddress;
    memset(&namingServerAddress, 0, sizeof(namingServerAddress));
    namingServerAddress.sin_family = AF_INET;
    namingServerAddress.sin_port = htons(namingServerPort);
    namingServerAddress.sin_addr.s_addr = inet_addr(namingServerIP);

    if (bind(namingServerSocket, (struct sockaddr *)&namingServerAddress, sizeof(namingServerAddress)) < 0)
    {
        perror("Error binding Naming Server Storage server socket");
        close(namingServerSocket);
        exit(EXIT_FAILURE);
    }

    if (listen(namingServerSocket, SOMAXCONN) < 0)
    {
        perror("Error listening on Naming Server Storage server socket");
        close(namingServerSocket);
        exit(EXIT_FAILURE);
    }

    printf("Naming Server initialized and listening for Storage servers on port %d\n", namingServerPort);

    while (1)
    {
        int storageServerSocket = accept(namingServerSocket, NULL, NULL);
        if (storageServerSocket < 0)
        {
            perror("Error accepting Storage Server connection");
            continue;
        }

        if (storageServerCount < maxStorageServers)
        {
            struct StorageServer ss;
            if (recv(storageServerSocket, &ss, sizeof(ss), 0) < 0)
            {
                perror("Error receiving data from Storage Server");
                continue;
            }
            else
            {
                regss[storageServerCount].accessiblePaths = NULL;
                regss[storageServerCount].serverID = storageServerCount;
                strcpy(regss[storageServerCount].ip, ss.ip);
                regss[storageServerCount].nmPort = ss.nmPort;
                regss[storageServerCount].clientPort = ss.clientPort;
                char recvap[4096];
                strcpy(recvap, ss.accessiblePaths);
                int count = 0;
                char *token = strtok(recvap, ",");
                while (token != NULL)
                {
                    regss[storageServerCount].accessiblePaths = realloc(regss[storageServerCount].accessiblePaths, (count + 1) * sizeof(char *));
                    regss[storageServerCount].accessiblePaths[count] = malloc(strlen(token) + 1);
                    strcpy(regss[storageServerCount].accessiblePaths[count], token);
                    count++;
                    token = strtok(NULL, ",");
                }
                regss[storageServerCount].numofapaths = count;

                printf("Received data from Storage Server %d:\n", storageServerCount);
                printf("IP: %s\n", regss[storageServerCount].ip);
                printf("Port for NM Connection: %d\n", regss[storageServerCount].nmPort);
                printf("Port for Client Connection: %d\n", regss[storageServerCount].clientPort);
                printf("Accessible Paths:\n");
                for (int i = 0; i < count; i++)
                {
                    printf("%s\n", regss[storageServerCount].accessiblePaths[i]);
                }
                printf("No.of Accessible paths - %d\n", regss[storageServerCount].numofapaths);

                storageServerCount++;
            }
        }
        else
        {
            printf("Maximum number of Storage Servers reached. Ignoring new connections.\n");
        }

        close(storageServerSocket);
    }

    return NULL;
}

int main()
{
    if (pthread_create(&clientThread, NULL, clientConnectionHandler, NULL) != 0)
    {
        perror("Error creating Client connection handler thread");
        exit(EXIT_FAILURE);
    }

    if (pthread_create(&storageThread, NULL, storageServerConnectionHandler, NULL) != 0)
    {
        perror("Error creating Storage server connection handler thread");
        exit(EXIT_FAILURE);
    }

    pthread_join(clientThread, NULL);
    pthread_join(storageThread, NULL);

    return 0;
}