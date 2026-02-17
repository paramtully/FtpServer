#ifndef CSftp5
#define CSftp5

#include <stdio.h>
#include "dir.h"
#include "usage.h"
#include <pthread.h>
#include <stdbool.h>
#include <time.h>


// Here is an example of how to use the above function. It also shows
// one how to get the arguments passed on the command line.
/* this function is run by the second thread */

/*
** server.c -- a stream socket server demo
*/

#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <sys/wait.h>
#include <signal.h>
#include <sys/select.h>
#include <ifaddrs.h>


#define BACKLOG 10   // how many pending connections queue will hold
#define VALID_USERNAME "cs317"
#define DELIMITOR " \t\r\n\v\f"
#define PORT_SIZE 20

int port;

struct {
  int is_logged_in;
  int is_active;
  int is_binary;
  int is_pasv;
  int pasv_fd;
  char *root;
  int pasv_port;
} typedef client_info_t;

struct errors {
    char *e125;
    char *e200;
    char *e202;
    char *e211;
    char *e212;
    char *e213;
    char *e214;
    char *e215;
    char *e220;
    char *e221;
    char *e225;
    char *e226;
    char *e227;
    char *e230;
    char *e250;
    char *e257;
    char *e331;
    char *e332;
    char *e350;
    char *e421;
    char *e425;
    char *e426;
    char *e450;
    char *e451;
    char *e452;
    char *e500;
    char *e501;
    char *e502;
    char *e503;
    char *e504;
    char *e530;
    char *e532;
    char *e550;
    char *e551;
    char *e552;
    char *e553;
    char *suffix;
} errors = {.e125 = "125 Data connection already open; transfer starting.\r\n",
            .e200 = "200 Command okay.\r\n",
            .e202 = "202 Command not implemented, superfluous at this site.\r\n",
            .e211 = "211 System status, or system help reply.\r\n",
            .e212 = "212 Directory status.\r\n",    
            .e213 = "213 File status.\r\n",
            .e214 = "214 Help message.\r\n",
            .e215 = "215 NAME system type.\r\n",
            .e220 = "220 Service ready for new user.\r\n",
            .e221 = "221 Service closing control connection. Logged out if appropriate.\r\n",
            .e225 = "225 Data connection open; no transfer in progress.\r\n",
            .e226 = "226 Closing data connection. Requested file action successful (for example, file transfer or file abort).\r\n",
            .e227 = "227 Entering Passive Mode",
            .e230 = "230 User logged in, proceed.\r\n",
            .e250 = "250 Requested file action okay, completed.\r\n",
            .e257 = "257 'PATHNAME' created.\r\n",
            .e331 = "331 User name okay, need password.\r\n",
            .e332 = "332 Need account for login.\r\n",
            .e350 = "350 Requested file action pending further information.\r\n",
            .e421 = "421 Service not available, closing control connection.\r\n",
            .e425 = "425 Can't open data connection.\r\n",
            .e426 = "426 Connection closed; transfer aborted.\r\n",
            .e450 = "450 Requested file action not taken.\r\n",
            .e451 = "451 Requested action aborted: local error in processing.\r\n",
            .e452 = "452 Requested action not taken. Insufficient storage space in system.\r\n",
            .e500 = "500 Syntax error, command unrecognized.\r\n",
            .e501 = "501 Syntax error in parameters or arguments.\r\n",
            .e502 = "502 Command not implemented.\r\n",
            .e503 = "503 Bad sequence of commands.\r\n",
            .e504 = "504 Command not implemented for that parameter.\r\n",
            .e530 = "530 Not logged in.\r\n",
            .e532 = "532 Need account for storing files.\r\n",
            .e550 = "550 Requested action not taken. File unavailable (e.g., file not found, no access).\r\n",
            .e551 = "551 Requested action aborted: page type unknown.\r\n",
            .e552 = "552 Requested file action aborted. Exceeded storage allocation (for current directory or dataset).\r\n",
            .e553 = "553 Requested action not taken. File name not allowed.\r\n",
            .suffix = "\r\n",
            };

// list of commands
enum FTP_CMD {
 INVALID = -1,
 USER,
 QUIT,
 CWD,
 CDUP,
 TYPE,
 MODE,
 STRU,
 RETR,
 PASV,
 NLST
};

// struct mapping an FTP_CMD given by user to the args received
struct ftp_cmd {
  enum FTP_CMD cmd;
  char *args;
} typedef ftp_cmd;

/// @brief converts the command to its associated enum representation
enum FTP_CMD get_cmd(char* raw_args) {
  char cpy[strlen(raw_args)];
  strcpy(cpy, raw_args);
  char *str_cmd = strtok(cpy, DELIMITOR);
  if      (strcasecmp(str_cmd, "user") == 0) return USER;
  else if (strcasecmp(str_cmd, "quit") == 0) return QUIT;
  else if (strcasecmp(str_cmd, "cwd") == 0)  return CWD;
  else if (strcasecmp(str_cmd, "cdup") == 0) return CDUP;
  else if (strcasecmp(str_cmd, "type") == 0) return TYPE;
  else if (strcasecmp(str_cmd, "mode") == 0) return MODE;
  else if (strcasecmp(str_cmd, "stru") == 0) return STRU;
  else if (strcasecmp(str_cmd, "retr") == 0) return RETR;
  else if (strcasecmp(str_cmd, "pasv") == 0) return PASV;
  else if (strcasecmp(str_cmd, "nlst") == 0) return NLST;
  else return INVALID;
}

/// @brief counts number of args and separates each arg into an array of arguments arg_array.
///        Includes the original command as the first element
/// @param args 
/// @param split_args 
/// @return number of arguments in args
int split_args(char *raw_args, char **args_array) {
    char *iterator = raw_args;
    int num_args = 0;
    iterator = strtok(iterator, DELIMITOR);
    while (iterator != NULL) {
        args_array[num_args++] = iterator;
        iterator = strtok(NULL, DELIMITOR);
    }
    return num_args;
}

/// @brief handles login. Fills the buffer with the correct response message.
/// @param args 
/// @param num_args 
/// @param buffer 
/// @return length of the message being sent (via buffer)
int login(char** args, int num_args, char *buffer, client_info_t *client_info) {
    if (num_args != 2) {
        return snprintf(buffer, BUFSIZ, "%s", errors.e501);
    } else if (strcasecmp(args[1], VALID_USERNAME) == 0) {
        client_info->is_logged_in = 1;
        return snprintf(buffer, BUFSIZ, "%s", errors.e230);
    } else {
        client_info->is_logged_in = 0;
        return snprintf(buffer, BUFSIZ, "%s", errors.e530);
    }
}

/// @brief handles quitting of
/// @param args 
/// @param num_args 
/// @param buffer 
/// @return length of the message being sent (via buffer)
int quit(char **args, int num_args, char *buffer, client_info_t *client_info) {
  if (num_args != 1) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e501);
  } else {
    client_info->is_logged_in = 0;
    client_info->is_active = 0;
    return snprintf(buffer, BUFSIZ, "%s", errors.e221);
  }
}

/// @brief change the working directory
/// @param args 
/// @param num_args 
/// @param buffer 
/// @return length of the message being sent in the buffer
int cwd(char **args, int num_args, char *buffer, client_info_t *client_info) {
  if (num_args != 2) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e501);
  }
  if (!client_info->is_logged_in) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e530);
  }
  char *path = args[1];
  // do not allow path that starts with ./ or contains ../
  if (strncmp(path, "./", 2) == 0 || strstr(path, "../") != NULL) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e550);
  }
  if (chdir(path) == 0) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e200);
  } else {
    return snprintf(buffer, BUFSIZ, "%s", "Error changing directory\r\n");
  }
}

/// @brief change the working directory to the parent of current directory
/// @param args 
/// @param num_args 
/// @param buffer 
/// @return length of the message being sent in the buffer
int cdup(char **args, int num_args, char *buffer, client_info_t *client_info) {
  if (num_args != 1) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e501);
  } 
  if (!client_info->is_logged_in) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e530);
  }
  char curr_path[1024];
  getcwd(curr_path, 1024);
  // do not allow access to parent of starting directory
  if (!strcasecmp(curr_path, client_info->root)) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e550);
  }
  // else go to parent dir
  if (chdir("..") == 0) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e200);
  } else {
    return snprintf(buffer, BUFSIZ, "%s", "Error changing directory\r\n");
  }
}

/// @brief sets to mode of the ftp server
/// @param args 
/// @param num_args 
/// @param buffer 
/// @return length of the message being sent in the buffer
int mode(char **args, int num_args, char *buffer, client_info_t *client_info) {
  if (!client_info->is_logged_in) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e530);
  }
  if (num_args != 2) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e501);
  } else if (strcasecmp(args[1], "S") == 0) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e200);
  } else {
    return snprintf(buffer, BUFSIZ, "501 Mode not supported.\r\n");
  }
}

/// @brief sets the structure of the ftp server
/// @param args 
/// @param num_args 
/// @param buffer 
/// @return length of the message being sent in the buffer
int stru(char **args, int num_args, char *buffer, client_info_t *client_info) {
  if (!client_info->is_logged_in) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e530);
  }
  if (num_args != 2) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e501);
  } else if (strcasecmp(args[1], "F") == 0) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e200);
  } else {
    return snprintf(buffer, BUFSIZ, "501 Structure not supported.\r\n");
  }
}


/// @brief sets the representation type of the files being transmitted
/// @param args 
/// @param num_args 
/// @param buffer 
/// @param  client_info
/// @return length of message being sent in buffer
int type(char **args, int num_args, char *buffer, client_info_t *client_info) {
  if (!client_info->is_logged_in) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e530);
  }
  if (num_args != 2) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e501);
  } else if (strcasecmp(args[1], "I") == 0) {
    client_info->is_binary = 1;
    return snprintf(buffer, BUFSIZ, "%s", errors.e200);
  } else if (strcasecmp(args[1], "A") == 0) {
    client_info->is_binary = 0;
    return snprintf(buffer, BUFSIZ, "%s", errors.e200);
  } else {
    return snprintf(buffer, BUFSIZ, "501 Type not supported.\r\n");
  }
}

/// @brief populates buffer with correct error message and 
///        sets client connection up to safely be disconnected afterwards
/// @param buffer 
/// @param client_info 
int handle_pasv_fail(char *buffer, client_info_t *client_info) {
  client_info->is_pasv = 0;
  client_info->is_active = 0;
  return snprintf(buffer, BUFSIZ, "%s", errors.e421);
}

int pasv(char **args, int num_args, char *buffer, client_info_t *client_info) {

  // get port for current thread
  client_info->pasv_port = 1024 + (rand() % (65535 - 1024));
  char pasv_port[PORT_SIZE];
  snprintf(pasv_port, PORT_SIZE, "%d", client_info->pasv_port); 

  // create tcp socket
  client_info->pasv_fd = socket(PF_INET, SOCK_STREAM, 0);
  if (client_info->pasv_fd < 0) {
    return handle_pasv_fail(buffer, client_info);
  }

  // Find the next available ip
  struct ifaddrs *potential_ip;
  struct sockaddr_in *sa;

  // find ip address
  getifaddrs(&potential_ip);
  for (struct ifaddrs *ifa = potential_ip; ifa; ifa = ifa->ifa_next) {
    if (ifa->ifa_addr && ifa->ifa_addr->sa_family == AF_INET) {
      sa = (struct sockaddr_in*) ifa->ifa_addr;
    }
  }
  freeifaddrs(potential_ip);

  // Initialize fields of socket address
  struct sockaddr_in adr, pasv_adr;
  adr.sin_family = AF_INET;
  adr.sin_port = htons(client_info->pasv_port);
  adr.sin_addr.s_addr = sa->sin_addr.s_addr;
  memset(adr.sin_zero, '\0', sizeof adr.sin_zero);
  bzero(&pasv_adr, sizeof pasv_adr);

  // allow program to reuse port
  int yes = 1;
  if (setsockopt(client_info->pasv_fd,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof yes) == -1) {
    return handle_pasv_fail(buffer, client_info);
  } 

  // bind socket to port
  if (bind(client_info->pasv_fd, (struct sockaddr *)&adr, sizeof adr) == -1) {
    return handle_pasv_fail(buffer, client_info);
  }

  // listen for attempts at connecting
  if (listen(client_info->pasv_fd, 10) == -1) {
    return handle_pasv_fail(buffer, client_info);
  }

  // get pasv ip
  int pasv_ip[4];
  socklen_t len = sizeof pasv_adr;
  getsockname(client_info->pasv_fd, (struct sockaddr *) &pasv_adr, &len);
  char *host = inet_ntoa(pasv_adr.sin_addr);
  sscanf(host, "%d.%d.%d.%d", &pasv_ip[0], &pasv_ip[1], &pasv_ip[2], &pasv_ip[3]);

  client_info->is_pasv = 1;
  return snprintf(buffer, BUFSIZ, "%s (%d,%d,%d,%d,%d,%d)\r\n", 
                errors.e227, pasv_ip[0], 
                pasv_ip[1], pasv_ip[2], pasv_ip[3], 
                (client_info->pasv_port / 256), (client_info->pasv_port % 256));
}

int pasv_client_accept(char *buffer, client_info_t *client_info, int fd) {
  // set timeout
  struct timeval timeout;
  timeout.tv_sec = 30;
  timeout.tv_usec = 0;
  fd_set timefd;
  FD_ZERO(&timefd);
  FD_SET(client_info->pasv_fd, &timefd);
  int wait = select(client_info->pasv_fd + 1, &timefd, NULL, NULL, &timeout);

  if (wait < 0) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e450);
  }
  
  listen(client_info->pasv_fd, BACKLOG);

  int client_data = -1;
  struct sockaddr_in client_socket;
  socklen_t client_socklen = sizeof(struct sockaddr_in);
  
  if (FD_ISSET(client_info->pasv_fd, &timefd)) {
    client_data = accept(client_info->pasv_fd, (struct sockaddr *) &client_socket,
                      &client_socklen);
  }

  return client_data;
}

/// @brief produces a directory listing
/// @param args 
/// @param num_args 
/// @param buffer 
/// @param  client_info
/// @return length of message being sent in buffer
int nlst(char **args, int num_args, char *buffer, client_info_t *client_info, int fd) {
  if (!client_info->is_logged_in) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e530);
  }
  if (num_args != 1) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e501);
  }
  if (!client_info->is_pasv) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e503);
  }
  send(fd, errors.e125, strlen(errors.e125), 0);

  int client_data = pasv_client_accept(buffer, client_info, fd);
  char cl_path[1024];
  getcwd(cl_path, sizeof(cl_path));
  int response = listFiles(client_data, cl_path);
  close(client_info->pasv_fd);
  close(client_data);

  // check if listFiles returned error
  if (response == -1) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e550);
  } else if (response == -2) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e450);
  } else {
    return snprintf(buffer, BUFSIZ, "%s", errors.e226);
  }
}

/// @brief retrieve a copy of the file
/// @param args 
/// @param num_args 
/// @param buffer 
/// @param  client_info
/// @param fd
/// @return length of message being sent in buffer
int retr(char **args, int num_args, char *buffer, client_info_t *client_info, int fd) {
  if (!client_info->is_logged_in) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e530);
  }
  if (num_args != 2) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e501);
  }
  // do not allow path that starts with ./ or contains ../
  if (strncmp(args[1], "./", 2) == 0 || strstr(args[1], "../") != NULL) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e550);
  }
  int data_client = pasv_client_accept(buffer, client_info, fd);

  FILE *file;
  file = fopen(args[1], "r");
  if (file != NULL) {
    fseek(file, 0, SEEK_SET);
    char file_buf[2048];
    size_t read_size = 0;
    size_t send_size = 0;
    while ((read_size = fread(file_buf, 1, 2048, file)) > 0) {
      send_size = send(data_client, file_buf, read_size, 0);
      if (send_size < 0 || send_size < read_size) {
        return snprintf(buffer, BUFSIZ, "%s", errors.e450);
      }
    } 
  } else {
    return snprintf(buffer, BUFSIZ, "%s", errors.e450); 
  }
  if (fclose(file)) {
    return snprintf(buffer, BUFSIZ, "%s", errors.e450); 
  } else {
    return snprintf(buffer, BUFSIZ, "%s", errors.e226);  
  }
}


/// @brief handles command and arguments
/// @param cmd 
/// @param buffer 
/// @return length of message being sent (via buffer)
int switchLadder(ftp_cmd *cmd, char *buffer, client_info_t *client_info, int fd) {
    char *args[BUFSIZ];
    int num_args = split_args(cmd->args, args);
  switch(cmd->cmd) {
    case USER: return login(args, num_args, buffer, client_info);
    case QUIT: return quit(args, num_args, buffer, client_info);
    case CWD: return cwd(args, num_args, buffer, client_info);
    case CDUP: return cdup(args, num_args, buffer, client_info);
    case TYPE: return type(args, num_args, buffer, client_info);
    case MODE: return mode(args, num_args, buffer, client_info);
    case STRU: return stru(args, num_args, buffer, client_info);
    case RETR: return retr(args, num_args, buffer, client_info, fd);
    case PASV: return pasv(args, num_args, buffer, client_info);
    case NLST: return nlst(args, num_args, buffer, client_info, fd);
    default: return snprintf(buffer, BUFSIZ, "%s", errors.e500);
  }
  return -1; // in case of error
}

/// @brief initializes the clients info to the values expected at the start of a connection
/// @param client_info 
void init_client_info(client_info_t *client_info) {
  client_info->is_active = true;
  client_info->is_logged_in = false;
  client_info->is_binary = false;
  client_info->is_pasv = 0;
  client_info->pasv_fd = -1;
  char root_path[1024];
  getcwd(root_path, 1024);
  client_info->root = root_path;
  client_info->pasv_fd = 0;
  client_info->pasv_port = -1;
}

/// @brief manages the thread created after a successful connection with a client
/// @param args 
void *handleClient(void *args) {
  client_info_t client_info;
  init_client_info(&client_info);
  int fd = *((int*) args);

  char* msg = errors.e220;
  if (send(fd, msg, strlen(msg), 0) < 0) {
    perror("Failed to send to the socket1");
  }
  char raw_args[BUFSIZ];
  while (client_info.is_active) {

    /* create buffer to receive data from user */
    bzero(raw_args, BUFSIZ);

    /* receive the data from the user with error handling */
    int response_length = recv(fd, raw_args, BUFSIZ, 0);
    if (response_length < 0) {
      perror("Response not received");
      break;
    } else if (response_length == 0) {
      perror("Connection has been closed");
      break;
    } else {
      /* parse into a ftp_cmd object */
      ftp_cmd cmd;
      cmd.args = raw_args;
      cmd.cmd = get_cmd(raw_args);

      /* create buffer to be sent back to user */
      char buffer[BUFSIZ];
      bzero(buffer, BUFSIZ);

      /* pass ftp_cmd object into switch latter */
      int buflen = switchLadder(&cmd, buffer, &client_info, fd); 

      /* send and handle error cases (length != sent length)*/
      if (send(fd, buffer, buflen, 0) != buflen) {
        perror("Failed to send response to client");
      }
    }
  }
  return NULL;
}


void sigchld_handler(int s)
{
    // waitpid() might overwrite errno, so we save and restore it:
    int saved_errno = errno;

    while(waitpid(-1, NULL, WNOHANG) > 0);

    errno = saved_errno;
}


// get sockaddr, IPv4 or IPv6:
void *get_in_addr(struct sockaddr *sa)
{
    if (sa->sa_family == AF_INET) {
        return &(((struct sockaddr_in*)sa)->sin_addr);
    }

    return &(((struct sockaddr_in6*)sa)->sin6_addr);
}

int main(int argc, char **argv)
{
    // Check the command line arguments
    // if (argc != 2 || port < 1024 || port > 65535) {
    //   usage(argv[0]);
    //   return -1;
    // }

    port = atoi(argv[1]);

    int sockfd, new_fd;  // listen on sock_fd, new connection on new_fd
    struct sockaddr_in their_addr; // connector's address information
    struct sockaddr_in adr;
    socklen_t sin_size;
    int yes=1;
    char s[INET6_ADDRSTRLEN];
    pthread_t thread;

    // create the TCP socket
    if ((sockfd = socket(PF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // Initialize fields of socket address
    adr.sin_family = AF_INET;
    adr.sin_port = htons(port);
    adr.sin_addr.s_addr = htonl(INADDR_ANY);
    memset(adr.sin_zero, '\0', sizeof adr.sin_zero);
    
    // allow program to reuse port
    if (setsockopt(sockfd,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof yes) == -1) {
        perror("setsockopt");
        exit(1);
    } 

    // bind socket to port
    if (bind(sockfd, (struct sockaddr *)&adr, sizeof adr) == -1) {
        close(sockfd);
        perror("server: bind");
        exit(EXIT_FAILURE);
    };

    // listen for attempts at connecting
    if (listen(sockfd, 10) == -1) {
        perror("listen FAILED");
        exit(1);
    }

    printf("server: waiting for connections...\n");

    while(1) {  // main accept() loop
        sin_size = sizeof(struct sockaddr_in);
        if ((new_fd = accept(sockfd, (struct sockaddr *)&their_addr, &sin_size)) == -1) {
            perror("accept failed");
            continue;
        }  
        inet_ntop(AF_INET, &(their_addr.sin_addr), s, INET_ADDRSTRLEN);
        printf("server: got connection from %s\n", s);
        
        // set up client thread
        if (pthread_create(&thread, NULL, handleClient, &new_fd) == -1) {
          perror("thread failed");
          continue;
        }
        pthread_join(thread, NULL);
        printf("client thread closed\n");
    }
    return 0;
}

#endif