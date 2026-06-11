/*
 * Auth: Maalyar Ahmadzai
    Course: CSCI-3550 (Sec: 001)
    Desc: server program for TCP file transfer project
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
/* prototypes for signal handler and cleanup and listening socket id*/
int listen_fd = -1;
void SIGINT_handler(int sig);
void cleanup(void);

/* SIGINT handler for the client */
void SIGINT_handler(int sig)
{
    fprintf(stderr, "server: Server interrupted. Shutting down.\n");

    if (listen_fd > 0)
        close(listen_fd);

    cleanup();

    exit(EXIT_FAILURE);
}

void cleanup(void)
{
    if (listen_fd > 0)
    {
        close(listen_fd);
        listen_fd = -1;
    }
}

int main(int argc, char *argv[])

{
    int port; /* iniate our port SERVER SIDE NOT CLIENT*/
    struct sockaddr_in sa;
    struct sockaddr_in cl_sa;
    socklen_t cl_sa_len;
    int cl_sockfd;
    int val = 1;
    int file_index = 1;
    char *inbuf = NULL;
    int total_bytes;
    int n;
    int fd;
    char filename[64];
/* variable declarations above*/
    /* SIGINT handler registration */
    signal(SIGINT, SIGINT_handler);

    /* usage */
    if (argc != 2)
    {
        printf("server: USAGE: server <listen_Port>\n");
        return 1;
    }
    port = atoi(argv[1]);

    if (port >= 0 && port <= 1023)
    {
        fprintf(stderr, "server: ERROR: Port number is privileged.\n");
        return 1;
    }

    inbuf = (char *)malloc(BUF_SIZE); /*allocate buffer and use malloc (memory allocation)*/
    if (inbuf == NULL)
    {
        fprintf(stderr, "server: ERROR: Failed to allocate memory.\n"); /* error message if allocation fails */
        return 1;
    }
    listen_fd = socket(AF_INET, SOCK_STREAM, 0); /* create out listening socket */
    if (listen_fd < 0)
    {
        fprintf(stderr, "server: ERROR: Failed to create socket.\n");
        free(inbuf);
        return 1;
    }

    if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR,
                   (const void *)&val, sizeof(val)) != 0)
    {
        fprintf(stderr, "server: ERROR: Failed to bind socket.\n");
        close(listen_fd);
        free(inbuf);
        return 1;
    }
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;

    if (inet_aton("127.0.0.1", &sa.sin_addr) == 0)
    {
        fprintf(stderr, "server: ERROR: Failed to bind socket.\n");
        close(listen_fd);
        free(inbuf);
        return 1;
    }

    sa.sin_port = htons((unsigned short)port);
    if (bind(listen_fd, (struct sockaddr *)&sa, sizeof(sa)) != 0) /* bind the socket to the appropriate parameters */
    {
        fprintf(stderr, "server: ERROR: Failed to bind socket.\n");
        close(listen_fd);
        free(inbuf); /* free the input buffer */
        return 1;
    }

    if (listen(listen_fd, 32) != 0) /* listen for incoming connections */
    {
        fprintf(stderr, "server: ERROR: listen(): Failed.\n"); /*incase fails*/
        close(listen_fd);
        free(inbuf);
        return 1;
    }

    while (1)
    {
        printf("server: Awaiting TCP connections over port %d...\n", port);
        cl_sa_len = sizeof(cl_sa);
        memset(&cl_sa, 0, sizeof(cl_sa));

        cl_sockfd = accept(listen_fd,
                           (struct sockaddr *)&cl_sa,
                           &cl_sa_len);

        if (cl_sockfd < 0)
        {
            fprintf(stderr, "server: ERROR: While attempting to accept a connection.\n");
            continue;
        }

        printf("server: Connection accepted!\n");
        printf("server: Receiving file...\n");

        total_bytes = 0;

        /* receive loop */
        while ((n = recv(cl_sockfd,
                         inbuf + total_bytes,
                         BUF_SIZE - total_bytes,
                         0)) > 0)
        {
            total_bytes += n;

            if (total_bytes >= BUF_SIZE)
                break;
        }

        if (n < 0)
        {
            fprintf(stderr, "server: ERROR: Reading from socket.\n");
            close(cl_sockfd);
            continue;
        }
        printf("server: Connection closed.\n");
        sprintf(filename, "file-%02d.dat", file_index++);
        printf("server: Saving file: \"%s\"...\n", filename);
        fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0)
        {
            fprintf(stderr, "server: ERROR: Unable to create: %s.\n", filename);
            close(cl_sockfd);
            continue;
        }

        if (write(fd, inbuf, total_bytes) < 0)
        {
            fprintf(stderr, "server: ERROR: Unable to write: %s.\n", filename);
            close(fd);
            close(cl_sockfd);
            continue;
        }

        close(fd);

        printf("server: Done.\n\n");

        close(cl_sockfd);
    }

    return 0;
}










