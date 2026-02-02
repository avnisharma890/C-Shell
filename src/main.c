#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool is_builtin(const char *cmd) {
  return strcmp(cmd, "echo")==0 || strcmp(cmd, "exit")==0 || strcmp(cmd, "type")==0;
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
          printf("%s: not found\n", arg);
        }
        continue;
    }

    // invalid command
    printf("%s: command not found\n", command);
  }  

  return 0;
}
