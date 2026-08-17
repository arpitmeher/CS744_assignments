#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <fcntl.h>

#define SOCK_PATH "unix_socket_example"

void error(char *msg)
{
    perror(msg);
    exit(0);
}

int main(int argc, char *argv[])
{
    int sockfd, filefd, bytes_read, n;

    struct sockaddr_un serv_addr;
    char buffer[256];

    char* filename;

    if(argc != 2){
        printf("Error: filename not specified");
        return 1;
    }
    filename = argv[1];
    
    /* create socket, get sockfd handle */
    sockfd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        error("ERROR encountered when opening socket");
    }

    /* fill in server address */
    bzero((char *) &serv_addr, sizeof(serv_addr));
    serv_addr.sun_family = AF_UNIX;
    strcpy(serv_addr.sun_path, SOCK_PATH); 

    //open file for reading only
    filefd = open(filename, O_RDONLY);
    if (filefd < 0) {
        error("ERROR opening file");
    }

    //send file size using fstat
    struct stat file_stat;
    if(fstat(filefd, &file_stat) < 0){
        error("ERROR encountered when getting file stats");
    }

    int file_size = file_stat.st_size;
    printf("File size: %d bytes \n", file_size);

    if(sendto(sockfd,&file_size, sizeof(file_size), 0, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0){
        error("ERROR sending file size");
    }

    printf("Client sending file: %s\n", filename);
    while((bytes_read = read(filefd, buffer, 256)) > 0){
        n = sendto(sockfd,buffer, bytes_read, 0, (struct sockaddr*)&serv_addr, sizeof(serv_addr));
        if(n<0){
            error("ERROR encountered when writing to socket");
        }
    }

    if(bytes_read < 0){
        error("ERROR encountered when reading from file");
    }

    printf("File transfer complete.\n");
    close(filefd);
    close(sockfd);
    return 0;
}
