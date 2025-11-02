#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <pthread.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>

#define namingServerPort 12345
#define namingServerIP "127.0.0.1"
pthread_t connectionThread;
pthread_t receiveThread;
char buffer[4096];

int require;

int con=0;

struct StorageServer
{
    char ip[16];
    int nmPort;
    int clientPort;
    char accessiblePaths[1024];
};

struct nmssdata
{
    int nmssp;
    char ssip[16];
};

struct ssclientdata
{
    int ssclientp;
    char ssip[16];
};

struct Acknowledgment
{
    int success;
    char command[256];
    char filepath[1024];
};

char coppy[4096];
int size;
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>

int copyFileOrDirectory(const char *source, const char *destination) {
    struct stat sourceStat, destStat;

    if (stat(source, &sourceStat) == -1) {
        perror("Error getting source file/directory information");
        return 0;
    }

    if (stat(destination, &destStat) == -1) {
        perror("Error getting destination file/directory information");
        return 0;
    }

    if (S_ISDIR(sourceStat.st_mode)) {
        // Source is a directory
        if (!S_ISDIR(destStat.st_mode)) {
            fprintf(stderr, "Destination is not a directory\n");
            return 0;
        }

        DIR *dir = opendir(source);
        if (dir == NULL) {
            perror("Error opening source directory");
            return 0;
        }

        int result = 1;
        struct dirent *entry;
        char srcPath[1024];
        char destPath[1024];

        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                continue;
            }

            snprintf(srcPath, sizeof(srcPath), "%s/%s", source, entry->d_name);
            snprintf(destPath, sizeof(destPath), "%s/%s", destination, entry->d_name);

            if (!copyFileOrDirectory(srcPath, destPath)) {
                result = 0;
                break;
            }
        }

        closedir(dir);
        return result;
    } else {
        // Source is a file
        FILE *sourceFile, *destFile;
        char ch;

        sourceFile = fopen(source, "r");
        if (sourceFile == NULL) {
            perror("Error opening source file");
            return 0;
        }

        if (S_ISDIR(destStat.st_mode)) {
            // Destination is a directory, copy file to that directory
            char destFilePath[1024];
            snprintf(destFilePath, sizeof(destFilePath), "%s/%s", destination, strrchr(source, '/') + 1);

            destFile = fopen(destFilePath, "w");
            if (destFile == NULL) {
                fclose(sourceFile);
                perror("Error creating destination file");
                return 0;
            }

            while ((ch = fgetc(sourceFile)) != EOF) {
                fputc(ch, destFile);
            }

            fclose(destFile);
        } else {
            // Destination is a file, copy contents to that file
            destFile = fopen(destination, "w");
            if (destFile == NULL) {
                fclose(sourceFile);
                perror("Error creating destination file");
                return 0;
            }

            while ((ch = fgetc(sourceFile)) != EOF) {
                fputc(ch, destFile);
            }

            fclose(destFile);
        }

        fclose(sourceFile);
        printf("File copied successfully from %s to %s\n", source, destination);
        return 1;
    }
}



void* connectionHandler(void* arg) {
    struct ssclientdata* ssc = (struct ssclientdata*)arg;
    int ssocket = socket(AF_INET, SOCK_STREAM, 0);
    if (ssocket < 0) {
        perror("Error creating Storage Server TCP socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in ssAddress;
    memset(&ssAddress, 0, sizeof(ssAddress));

    ssAddress.sin_family = AF_INET;
    ssAddress.sin_port = htons(ssc->ssclientp);
    ssAddress.sin_addr.s_addr = inet_addr(ssc->ssip); // Listen on any available interface

    if (bind(ssocket, (struct sockaddr *)&ssAddress, sizeof(ssAddress)) < 0) {
        perror("Error binding Storage Server socket");
        close(ssocket);
        exit(EXIT_FAILURE);
    }

    if (listen(ssocket, SOMAXCONN) < 0) {
        perror("Error listening on Storage Server socket");
        close(ssocket);
        exit(EXIT_FAILURE);
    }

    printf("Storage Server initialized and listening on port %d\n", ssc->ssclientp);

    while (1) {
         require = accept(ssocket, NULL, NULL);
        // printf("r1\n");
        // printf("%d\n",require);
         con=1;
        if (require < 0) {
            perror("Error in accepting client sockets");
            close(ssocket);
            exit(EXIT_FAILURE);
        }
      //  char var[1024];
        // strcpy(var,"Varshitha");
        // send(nmsocket,var,sizeof(var),0);
        // Pass the accepted socket to the receive thread or handle it directly here
        // Example:
        // handleClientRequest(nmsocket); // Function to handle client request
    }

    close(ssocket);

    return NULL;
}

int deleteFileFolder(const char *path)
{
    int status = remove(path);
    if (status == 0)
    {
        printf("%s deleted successfully\n", path);
        return 1;
    }
    else
    {
        printf("Unable to delete %s\n", path);
        return 0;
    }
}

int createFileFolder(const char *path)
{
    char pathcopy[1024];
    char parentfolder[1024];
    strcpy(pathcopy, path);
    char *par = strrchr(pathcopy, '/');
    if (par != NULL)
    {
        size_t length = par - pathcopy;
        strncpy(parentfolder, pathcopy, length);
        parentfolder[length] = '\0';
    }
    else
    {
        strcpy(parentfolder, pathcopy);
    }
    if (strstr(path, ".") != NULL)
    {
        FILE *file = fopen(path, "w");
        if (file != NULL)
        {
            printf("File created successfully at path: %s\n", parentfolder);
            fclose(file);
            return 1;
        }
        else
        {
            fprintf(stderr, "Error creating file at %s\n", parentfolder);
            return 0;
        }
    }
    else
    {
        int status = mkdir(path, 0777);
        if (!status)
        {
            printf("Directory created successfully at path : %s\n", parentfolder);
            return 1;
        }
        else
        {
            fprintf(stderr, "Error creating directory at %s\n", parentfolder);
            return 0;
        }
    }
}

int readFile(const char *path)
{
    FILE *file = fopen(path, "r");
    if (file != NULL)
    {
        // char buffer[4096];
        while (fgets(buffer, sizeof(buffer), file) != NULL)
        {
            printf("%s\n", buffer);
        }
        if (feof(file))
        {
            printf("End of file reached\n");
            return 1;
        }
        else if (ferror(file))
        {
            perror("Error reading file");
            return 0;
        }
        fclose(file);
    }
    else
    {
        perror("File doesnot exists");
        return 0;
    }
}

int writeToFile(const char *path, const char *data)
{
    if (data != NULL)
    {
        FILE *file = fopen(path, "a");
        if (file != NULL)
        {
            fprintf(file, "%s", data);
            fclose(file);
            printf("Content written to file: %s\n", path);
            return 1;
        }
        else
        {
            perror("Error writing to file");
            return 0;
        }
    }
    else
    {
        printf("No content provided for writing.\n");
        return 0;
    }
}

int getInfo(const char* path)
{
    struct stat file_stat;
    if (stat(path, &file_stat) == 0){
        printf("File Information for: %s\n", path);

        char permissions[11];
        permissions[0] = (S_ISDIR(file_stat.st_mode)) ? 'd' : '-';
        permissions[1] = (file_stat.st_mode & S_IRUSR) ? 'r' : '-';
        permissions[2] = (file_stat.st_mode & S_IWUSR) ? 'w' : '-';
        permissions[3] = (file_stat.st_mode & S_IXUSR) ? 'x' : '-';
        permissions[4] = (file_stat.st_mode & S_IRGRP) ? 'r' : '-';
        permissions[5] = (file_stat.st_mode & S_IWGRP) ? 'w' : '-';
        permissions[6] = (file_stat.st_mode & S_IXGRP) ? 'x' : '-';
        permissions[7] = (file_stat.st_mode & S_IROTH) ? 'r' : '-';
        permissions[8] = (file_stat.st_mode & S_IWOTH) ? 'w' : '-';
        permissions[9] = (file_stat.st_mode & S_IXOTH) ? 'x' : '-';
        permissions[10] = '\0';

        printf("File Permissions (ls -l format): %s\n", permissions);
        strcpy(coppy,permissions);
        printf("File Size: %ld bytes\n", file_stat.st_size);
        size=file_stat.st_size;
        return 1;
    }
    else{
        perror("Error getting file information");
        return 0;
    }
}

void *receiveCommand(void *arg)
{
    
    struct nmssdata *ns = (struct nmssdata *)arg;
    int nmsocket;
    int ack;
    char commfromnm[1024];

    int ssocket = socket(AF_INET, SOCK_STREAM, 0);
    if (ssocket < 0)
    {
        perror("Error creating Storage Server TCP socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in ssAddress;
    memset(&ssAddress, 0, sizeof(ssAddress));

    ssAddress.sin_family = AF_INET;
    ssAddress.sin_port = htons(ns->nmssp);
    ssAddress.sin_addr.s_addr = inet_addr(ns->ssip);

    if (bind(ssocket, (struct sockaddr *)&ssAddress, sizeof(ssAddress)) < 0)
    {
        perror("Error binding Naming Server socket");
        close(ssocket);
        exit(EXIT_FAILURE);
    }

    if (listen(ssocket, SOMAXCONN) < 0)
    {
        perror("Error listening on Naming Server socket");
        close(ssocket);
        exit(EXIT_FAILURE);
    }

    printf("Storage Server initialized and listening on port %d\n", ns->nmssp);

    while (1)
    {
        nmsocket = accept(ssocket, NULL, NULL);
        if (nmsocket < 0)
        {
            perror("Error in accepting client sockets");
            close(ssocket);
            exit(EXIT_FAILURE);
        }

        bzero(commfromnm, sizeof(commfromnm));
        if (recv(nmsocket, commfromnm, sizeof(commfromnm), 0) < 0)
        {
            perror("Error in receiving data from client");
            exit(EXIT_FAILURE);
        }

        printf("%s\n", commfromnm);

        char *token = strtok(commfromnm, " ");
        if (strcmp(token, "CREATE") == 0)
        {
            struct Acknowledgment ack;
            strcpy(ack.command, "CREATE");
            token = strtok(NULL, " ");
            strcpy(ack.filepath, token);
            printf("Creating File/Folder......\n");
            int cre;
            cre = createFileFolder(token);
            if (cre == 1)
            {
                ack.success = 1;
                if (send(nmsocket, &ack, sizeof(ack), 0) < 0)
                {
                    perror("Error in sending data to client");
                    exit(EXIT_FAILURE);
                }
            }
            else if (cre == 0)
            {
                ack.success = 0;
                if (send(nmsocket, &ack, sizeof(ack), 0) < 0)
                {
                    perror("Error in sending data to client");
                    exit(EXIT_FAILURE);
                }
            }
        }
        else if (strcmp(token, "DELETE") == 0)
        {
            struct Acknowledgment ack;
            strcpy(ack.command, "DELETE");
            token = strtok(NULL, " ");
            strcpy(ack.filepath, token);
            printf("Deleting File/Folder......\n");
            int del;
            del = deleteFileFolder(token);
            if (del == 1)
            {
                ack.success = 1;
                if (send(nmsocket, &ack, sizeof(ack), 0) < 0)
                {
                    perror("Error in sending data to client");
                    exit(EXIT_FAILURE);
                }
            }
            else if (del == 0)
            {
                ack.success = 0;
                if (send(nmsocket, &ack, sizeof(ack), 0) < 0)
                {
                    perror("Error in sending data to client");
                    exit(EXIT_FAILURE);
                }
            }
        }
        else if(strcmp(token,"COPY")==0){
            struct Acknowledgment ack;
            char source[1024];
            char dest[1024];
            char var[1024];
            strcpy(ack.command, "COPY");
            token = strtok(NULL, " ");
            strcpy(source, token);
            token = strtok(NULL, " ");
            strcpy(dest,token);
            strcpy(var,source);
            strcat(var," ");
            strcat(var,dest);
            printf("%s\n",var);
            strcpy(ack.filepath,var);
            int copyStatus = copyFileOrDirectory(source, dest);
            if(copyStatus==1){
                ack.success=1;
                if (send(nmsocket, &ack, sizeof(ack), 0) < 0)
                {
                    perror("Error in sending data to client");
                    exit(EXIT_FAILURE);
                } 
            }
        }
        else if (strcmp(token, "READ") == 0)
        {
            struct Acknowledgment ack;
            strcpy(ack.command, "READ");
            token = strtok(NULL, " ");
            strcpy(ack.filepath, token);
            printf("Reading File ....%s\n", token);
            int read;
            read = readFile(token);
            if(read == 1)
            {
                ack.success = 1;
                if (send(nmsocket, &ack, sizeof(ack), 0) < 0)
                {
                    perror("Error in sending data to client");
                    exit(EXIT_FAILURE);
                }
                int par=0;
                while(con!=1){
                    par++;
                }
                char commm1[4096];
                strcpy(commm1,"READ");
                send(require,commm1,sizeof(commm1),0);
               // printf("%s\n",buffer);
               // printf("r2\n");
               // printf("%d\n",require);
                send(require,buffer,strlen(buffer),0);
               // printf("%d\n",p);
            }
            else if(read == 0)
            {
                ack.success = 0;
                if (send(nmsocket, &ack, sizeof(ack), 0) < 0)
                {
                    perror("Error in sending data to client");
                    exit(EXIT_FAILURE);
                }
            }
        }
        else if (strcmp(token, "WRITE") == 0)
        {
            struct Acknowledgment ack;
            strcpy(ack.command, "WRITE");
            char filepath[1024];
            char data[100000];
            token = strtok(NULL, " ");
            strcpy(filepath, token);
            strcpy(ack.filepath, token);
            printf("Writing to File ......%s\n", filepath);
            token = strtok(NULL, " ");
            strcpy(data, token);

            int write;
            write = writeToFile(filepath, data);
            if(write == 1)
            {
                ack.success = 1;
                if (send(nmsocket, &ack, sizeof(ack), 0) < 0)
                {
                    perror("Error in sending data to client");
                    exit(EXIT_FAILURE);
                }
            }
            else if(write == 0)
            {
                ack.success = 0;
                if (send(nmsocket, &ack, sizeof(ack), 0) < 0)
                {
                    perror("Error in sending data to client");
                    exit(EXIT_FAILURE);
                }
            }
            
        }
        
        else if(strcmp(token, "GETINFO") == 0)
        {
            struct Acknowledgment ack;
            strcpy(ack.command, "GETINFO");
            token = strtok(NULL, " ");
            strcpy(ack.filepath, token);
            printf("Getting information for file: %s\n", token);
            int get;
            get = getInfo(token);
            if (get == 1)
            {
                ack.success = 1;
                if (send(nmsocket, &ack, sizeof(ack), 0) < 0)
                {
                    perror("Error in sending data to client");
                    exit(EXIT_FAILURE);
                }
                
                int par=0;
                while(con!=1){
                    par++;
                }
                char commm[4096];
                strcpy(commm,"GETINFO");
                send(require,commm,sizeof(commm),0);
                send(require,coppy,strlen(coppy),0);
                char numberString[20]; // String buffer to hold the converted number

    // Convert the integer to a string
    snprintf(numberString, sizeof(numberString), "%d", size);

    // Send the number as a string
    if (send(require, numberString, strlen(numberString), 0) == -1) {
        perror("Send failed");
        exit(EXIT_FAILURE);
    }
            }
            else if (get == 0)
            {
                ack.success = 0;
                if (send(nmsocket, &ack, sizeof(ack), 0) < 0)
                {
                    perror("Error in sending data to client");
                    exit(EXIT_FAILURE);
                }
            }
        }
    }

    close(ssocket);
    close(nmsocket);

    return NULL;
}

void initializeStorageServer(int clientPort)
{
    struct StorageServer ss;

    char accessiblePaths[1024];
    int nmssport;

    bzero(ss.ip, sizeof(ss.ip));
    printf("Enter the IP address of the Storage Server: ");
    scanf("%s", ss.ip);

    printf("Enter a port for communication with Naming Server: ");
    scanf("%d", &nmssport);

    ss.nmPort = nmssport;
    ss.clientPort = clientPort;

    bzero(accessiblePaths, sizeof(accessiblePaths));
    printf("Enter the list of accessible paths: ");
    scanf("%s", accessiblePaths);
    strcpy(ss.accessiblePaths, accessiblePaths);

    int storageServerSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (storageServerSocket < 0)
    {
        perror("Error creating Storage Server TCP socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in namingServerAddress;
    memset(&namingServerAddress, 0, sizeof(namingServerAddress));

    namingServerAddress.sin_family = AF_INET;
    namingServerAddress.sin_port = htons(namingServerPort);
    namingServerAddress.sin_addr.s_addr = inet_addr(namingServerIP);

    if (connect(storageServerSocket, (struct sockaddr *)&namingServerAddress, sizeof(namingServerAddress)) < 0)
    {
        perror("Error connecting to Naming Server");
        close(storageServerSocket);
        exit(EXIT_FAILURE);
    }

    if (send(storageServerSocket, &ss, sizeof(ss), 0) < 0)
    {
        perror("Error sending data to server");
        exit(EXIT_FAILURE);
    }

    struct nmssdata nm;
    nm.nmssp = nmssport;
    strcpy(nm.ssip, ss.ip);

     struct ssclientdata c;
    c.ssclientp = ss.clientPort;
    strcpy(c.ssip, ss.ip);
   

     if (pthread_create(&connectionThread,NULL,connectionHandler,(void*)&c) != 0)
    {
        perror("Error creating receive thread");
        exit(EXIT_FAILURE);
    }


    if (pthread_create(&receiveThread, NULL, receiveCommand, (void *)&nm) != 0)
    {
        perror("Error creating receive thread");
        exit(EXIT_FAILURE);
    }

   
}

int main()
{
    int clientPort;
    printf("Enter the client port for Storage Server : ");
    scanf("%d", &clientPort);

    initializeStorageServer(clientPort);

    pthread_join(connectionThread, NULL);

    pthread_join(receiveThread, NULL);

    return 0;
}