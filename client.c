/*
 * Auth: Maalyar Ahmadzai
    Course: CSCI-3550 (Sec: 001)
    Desc: client program for TCP file transfer project
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define BUF_SIZE (10 * 1024 * 1024) /* max size of files we can send which is 10 Mib*/


int sock_fd = -1; /* socket file descriptor */
char *outbuf = NULL; /* output buffer is empty*/


void SIGINT_handler(int sig); /* prototype for singal handler */
void cleanup(void); /* prototype for cleanup function */

/* SIGINT handler for the client */
void SIGINT_handler( int sig ) {

    fprintf( stderr, "client: Client interrupted. Shutting down.\n" );

    cleanup();

    exit( EXIT_FAILURE );

} /* end SIGINT_handler() */

/* cleanup */
void cleanup(void)

{
    if (sock_fd >= 0)
    {
        close(sock_fd);
        sock_fd = -1;
    }

    if (outbuf != NULL)
    {
        free(outbuf);
        outbuf = NULL;
    }
}

int main(int argc, char *argv[])
{
    int port; /* port number */
    struct sockaddr_in sa; /*structure for address*/
    struct in_addr ia; /*where the IP address is stored i believe*/

    int i;
    int fd;
    /* here i am counting the bytes that we read, the bytes that we send, and total sent*/
    int bytes_read;
    int bytes_sent;
    int total_data_sent;

    unsigned short int port_short; /* since ports must be unsigned short integers */

  
    signal(SIGINT, SIGINT_handler);

   
    if (argc < 4)
    {
    /* reminding the user what 
      needs to be supplied in parameters*/
        printf("client: USAGE: client <server_IP> <server_Port> file1 file2 ...\n"); 
        return 1;
    }

   
    port = atoi(argv[2]);
    if (port >= 0 && port <= 1023)
    {
        fprintf(stderr, "client: ERROR: Port number is privileged.\n"); /* error checking if port is privileged  or nott*/
        return 1;
    }

    port_short = (unsigned short int)port; /*typecasting*/

    outbuf = (char *)malloc(BUF_SIZE); /* allocation */
    if (outbuf == NULL)
    {
        fprintf(stderr, "client: ERROR: Failed to allocate memory.\n"); /* error message if allocation fails */
        return 1;
    }

    /* we use inte_aton to convert the IP address */
    /* rememeber to ensure network byte order*/
    if (inet_aton(argv[1], &ia) == 0)
    {
        fprintf(stderr, "client: ERROR: connecting to %s:%s\n", argv[1], argv[2]);
        cleanup();
        return 1;
    }

    for (i = 3; i < argc; i++)
    {
        sock_fd = socket(AF_INET, SOCK_STREAM, 0); /*creating a socket for TCP, IPv4, with tag 0*/
        if (sock_fd < 0)
        {
            fprintf(stderr, "client: ERROR: Failed to create socket.\n"); /*in case socket creation fails*/
            cleanup(); 
            return 1;
        }

        memset(&sa, 0, sizeof(sa));
        /* below are structures we need*/
        sa.sin_family = AF_INET;
        sa.sin_addr = ia;
        sa.sin_port = htons(port_short);

        printf("client: Connecting to %s:%s...\n", argv[1], argv[2]);

        if (connect(sock_fd, (struct sockaddr *)&sa, sizeof(sa)) != 0) /* iniate connect with appropriate parameters*/
        {
            fprintf(stderr, "client: ERROR: connecting to %s:%s\n", argv[1], argv[2]);
            cleanup();
            return 1;
        }
        printf("client: Success!\n");
        printf("client: Sending: \"%s\"...\n", argv[i]);

        /* now being opening the file and reading contnets*/
        fd = open(argv[i], O_RDONLY);
        if (fd < 0) /* if there is nothing inside*/
        {
            fprintf(stderr, "client: ERROR: Failed to open: %s\n", argv[i]); /* error message if file cannot be opened  or nothing inside*/

            close(sock_fd); /* close socket on client side*/
            sock_fd = -1;

            printf("\n");
            continue;
        }

        while ((bytes_read = read(fd, outbuf, BUF_SIZE)) > 0) /* loop for reading bytes while buffer */
        {
            total_data_sent = 0;
            while (total_data_sent < bytes_read)
            {
                bytes_sent = send(sock_fd,
                                  (const void *)(outbuf + total_data_sent),
                                  bytes_read - total_data_sent,
                                  0); /* come back tot this, hard to understand */

                if (bytes_sent < 0)
                {
                    fprintf(stderr, "client: ERROR: While sending data.\n");
                    close(fd);
                    cleanup();
                    return 1;
                }
                total_data_sent += bytes_sent;
            }
        }
        if (bytes_read < 0)
        {
            fprintf(stderr, "client: ERROR: Unable to read: %s\n", argv[i]); /* incase of read error */
            close(fd); 
            cleanup();
            return 1;
        }

        close(fd);
        close(sock_fd); /* closing via way of socket descriptor*/
        sock_fd = -1;
        printf("client: Done.\n\n");
    }

    printf("client: File transfer(s) complete.\n");
    printf("client: Goodbye!\n");

    cleanup();

    return 0;
}


