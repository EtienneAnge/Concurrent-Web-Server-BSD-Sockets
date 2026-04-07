/* 
   Web server that can handle multiple browser
requests at the same time using BSD sockets.
   Usage:./server port (E.g. ./server 10000 )
*/
#include <stdio.h>
#include <sys/types.h>   // definitions of a number of data types used in socket.h and netinet/in.h
#include <sys/socket.h>  // definitions of structures needed for sockets, e.g. sockaddr
#include <netinet/in.h>  // constants and structures needed for internet domain addresses, e.g. sockaddr_in
#include <stdlib.h>
#include <strings.h>
#include <unistd.h>
#include <string.h>


void error(char *msg)
{
    perror(msg);
    exit(1);
}

char* get_content_type(char* filename);

int main(int argc, char *argv[])
{
   int sockfd, newsockfd; //descriptors rturn from socket and accept system calls
   int portno; // port number
   socklen_t clilen;
   
   char buffer[2048];

   char method[10], filename[256], protocol[10]; // var to parse the buffer
   char *file_to_open; // file requested by the client
   
   /*sockaddr_in: Structure Containing an Internet Address*/
   struct sockaddr_in serv_addr, cli_addr;
   
   int n;
   if (argc < 2) {
      fprintf(stderr,"ERROR, no port provided\n");
      exit(1);
   }
   
   /*Create a new socket
      AF_INET: Address Domain is Internet 
      SOCK_STREAM: Socket Type is STREAM Socket */
   sockfd = socket(AF_INET, SOCK_STREAM, 0);
   if (sockfd < 0) 
      error("ERROR opening socket");
   
   bzero((char *) &serv_addr, sizeof(serv_addr));
   portno = atoi(argv[1]); //atoi converts from String to Integer
   serv_addr.sin_family = AF_INET;
   serv_addr.sin_addr.s_addr = INADDR_ANY; //for the server the IP address is always the address that the server is running on
   serv_addr.sin_port = htons(portno); //convert from host to network byte order
   
   if (bind(sockfd, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0) //Bind the socket to the server address
            error("ERROR on binding");
   
   listen(sockfd,5); // Listen for socket connections. Backlog queue (connections to wait) is 5
   
   clilen = sizeof(cli_addr);

   while(1){ // a loop to receive several request
      /*accept function: 
      1) Block until a new connection is established
      2) the new socket descriptor will be used for subsequent communication with the newly connected client.
      */
      newsockfd = accept(sockfd, (struct sockaddr *) &cli_addr, &clilen);
      if (newsockfd < 0) 
            error("ERROR on accept");

      if (fork() == 0) { // create a fork to handle concurrent
         close(sockfd); // close the listener socket for the child

         bzero(buffer,2048);
         
         n = read(newsockfd,buffer,2047); //Read is a block function. It will read at most 2047 bytes

         
         sscanf(buffer, "%s %s %s", method, filename, protocol); // parse the buffer
         
         file_to_open = filename + 1;
         if (strcmp(filename, "/") == 0) { // by default, the file sent is index.html
            file_to_open = "index.html";
         }
         // print the request
         if (n < 0) error("ERROR reading from socket");
            printf("\n----- REQUEST RECEIVED -----\n%s",buffer); // write the content of the request in the terminal
            printf("--------------------------\n");

         // Response
         FILE *fp = fopen(file_to_open, "rb"); // open the file requested in binary reading

         if (fp == NULL) {
            // if the file doesnt exit, return 404 error
            char *not_found = "HTTP/1.1 404 Not Found\r\n\r\n404 File Not Found";
            n = write(newsockfd, not_found, strlen(not_found));
         } else {
            // send the header
            char header[512];
            sprintf(header, "HTTP/1.1 200 OK\r\nContent-Type: %s\r\n\r\n", get_content_type(file_to_open)); // build the sending request header
            n = write(newsockfd, header, strlen(header)); // send the request
            if (n < 0) error("ERROR writing to socket");

            // send the body block per block
            unsigned char file_buffer[1024];
            int bytes_read;
            while ((bytes_read = fread(file_buffer, 1, sizeof(file_buffer), fp)) > 0) {
               n = write(newsockfd, file_buffer, bytes_read);
               if (n < 0) error("ERROR writing to socket");
            }
            fclose(fp); // close the file requested
         }
         close(newsockfd); // close the sevice socket for the child
         exit(0);
      }

      close(newsockfd); // close the sevice socket for the parent  
   }
   
   
   close(sockfd);
   
   return 0; 
}

// function to handle several content type
char* get_content_type(char* filename) {
    if (strstr(filename, ".html")) return "text/html";
    if (strstr(filename, ".gif"))  return "image/gif";
    if (strstr(filename, ".jpg") || strstr(filename, ".jpeg")) return "image/jpeg";
    if (strstr(filename, ".mp3"))  return "audio/mpeg";
    if (strstr(filename, ".pdf"))  return "application/pdf";
    return "text/plain";
}
