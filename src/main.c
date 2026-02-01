#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

    if(strcmp(command, "exit")==0) {
      exit(0);
    }

    printf("%s: command not found\n", command);
  }  

  return 0;
}
