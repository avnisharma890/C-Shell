#include <stdio.h> // snprintf
#include <stdlib.h> // getenv
#include <string.h> // strtok
#include <unistd.h> // access
#include <sys/wait.h> 

// compile-time OS detection to select the correct PATH delimiter
#ifdef _WIN32
#define PATH_SEP ";"
#else 
#define PATH_SEP ":"
#endif

bool is_builtin(const char *cmd) {
  return strcmp(cmd, "echo")==0 || strcmp(cmd, "exit")==0 || strcmp(cmd, "type")==0;
}

void split_args(char *cmd, char **argv) {
  int argc = 0; // count the arguments found

  // find the first space, replace with '\0' and point to the start
  char *token = strtok(cmd," "); // strtok modifies the string

  while(token && argc<63) {
    argv[argc++] = token;
    token = strtok(NULL," "); // continue spliting the same string
  }

  // in Unix, argv ends when it hits NULL
  argv[argc] = NULL;
}

// fork → child runs command
// exec → child becomes program
// wait → parent pauses

// run external commands
void run_external(char **argv) {
  // create a child process; parent gets pid>0, child gets pid==0
  pid_t pid = fork(); 

  if(pid==0) { 
    // replace  this process with external program
    execvp(argv[0],argv); // (program name, argument list)

    // only runs if exec fails
    printf("%s: command not found\n", argv[0]);
    _exit(1); // avoid flushing buffer twice
  } else if(pid>0) { 
    // parent (shell) : wait for child to finish
    waitpid(pid,NULL,0);
  } else {
    // fork failed
    perror("fork");
  }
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
      (command[4] ==' ' || command[4] == '\0')) {
        if(command[4]=='\0') {
          printf("\n");
        } else {
          printf("%s\n", command+5); // skip echo
        }
        continue; // skip the 'command not found' logic
    }

    // handle type 
    if(strncmp(command, "type", 4)==0 && 
      (command[4]==' ' || command[4]=='\0')) {
        if(command[4]=='\0') { continue; }

        char *arg = command+5;

        if(is_builtin(arg)) {
          printf("%s is a shell builtin\n", arg); 
        } else {
          // handle PATH
          char full_path[4096];

          if(find_executable(arg,full_path,sizeof(full_path))) {
            printf("%s is %s\n",arg,full_path);
          } else {
            printf("%s: not found\n", arg);
          }
        }
        continue;
    }

    // handle external commands
    char *cmd_argv[64];
    split_args(command,cmd_argv);

    if(!is_builtin(cmd_argv[0])) {
      run_external(cmd_argv);
      continue;
    }

    // invalid command
    printf("%s: command not found\n", command);
  }  

  return 0;
}