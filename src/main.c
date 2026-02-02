#include <stdio.h> // snprintf
#include <stdlib.h> // getenv
#include <string.h> // strtok
#include <unistd.h> // access

// compile-time OS detection to select the correct PATH delimiter
#ifdef _WIN32
#define PATH_SEP ";"
#else 
#define PATH_SEP ":"
#endif


bool is_builtin(const char *cmd) {
  return strcmp(cmd, "echo")==0 || strcmp(cmd, "exit")==0 || strcmp(cmd, "type")==0;
}

int find_executable(const char *cmd, char *result, size_t size) {
  // get PATH env variable
  char *path = getenv("PATH");
  if(!path) return 0;

  char path_copy[4096];

  // copy path into local buffer to avoid string mutation
  strncpy(path_copy,path,sizeof(path_copy));
  path_copy[strcspn(path_copy, "\n")] = '\0'; // null-terminated

  // split PATH 
  char *dir = strtok(path_copy,PATH_SEP);

  // loop over each directory in PATH
  while(dir) {
    // build candidate path like "/usr/bin/ls"
    snprintf(result,size,"%s/%s",dir,cmd);

    // check if this file exists and has execute permission
    if(access(result,X_OK)==0) {
      return 1;
    }

    // move to the next path in the directory 
    dir = strtok(NULL,PATH_SEP);
  }
  return 0; // no executable found
}

int main(int argc, char *argv[]) {

  char command[1024]; // buffer for command
  setbuf(stdout, NULL); // flush

  while(1) {
    // print prompt
    printf("$ ");

    // read input
    if(fgets(command,sizeof(command),stdin)==NULL) {
      break;
    }

    // eliminate trailing space
    command[strcspn(command, "\n")] = '\0';

    // exit
    if(strcmp(command, "exit")==0) {
      exit(0);
    }

    // handle echo
    if(strncmp(command, "echo", 4)==0 && 
      command[4] ==' ' || command[4] == '\0') {
        if(command[4]=='\0') {
          printf("\n");
        } else {
          printf("%s\n", command+5); // skip echo
        }
        continue; // skip the 'command not found' logic
    }

    // handle type 
    if(strncmp(command, "type", 4)==0 && 
      command[4]==' ' || command[4]=='\0') {
        if(command[4]=='\0') { continue; }

        char *arg = command+5;

        if(is_builtin(arg)) {
          printf("%s is a shell builtin\n", arg); 
        } else {
          // handle PATH
          char full_path[4069];

          if(find_executable(arg,full_path,sizeof(full_path))) {
            printf("%s is %s\n",arg,full_path);
          } else {
            printf("%s: not found\n", arg);
          }
        }
        continue;
    }

    // invalid command
    printf("%s: command not found\n", command);
  }  

  return 0;
}
