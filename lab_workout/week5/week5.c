#include <linux/limits.h>
#include <readline/history.h>
#include <readline/readline.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAX_ARGS 1000

int stoi(char *s) {
	if(s == NULL) return 0;
	int ret = 0;
	for(int i = 0; s[i]; ++i) {
		ret = ret * 10 + s[i] - '0';
	}
	return ret;
}

int main() {
	char *cmd;
	
	while(1) {
		cmd = readline("$ ");
		
		if(cmd == NULL) {
			printf("Error: Failed to read input\n");
			exit(1);
		}

		//add_history(cmd);
		//printf("You Entered: %s\n", cmd);
	
		char* args[MAX_ARGS];
		char* save_ptr;
		char* ptr = strtok_r(cmd, " ", &save_ptr);
		int i = 0;
		while(ptr != NULL) {
			if(i >= MAX_ARGS - 1) {
				printf("Error: Too many arguments\n");
				exit(2);
			}
			//printf("%d %s#\n", i, ptr);
			args[i++] = ptr;
			ptr = strtok_r(NULL, " ", &save_ptr);
		}
		args[i] = NULL;
	
		if(!strcmp(args[0], "exit")) {
			//printf("exit *%d*\n", stoi(args[1]));
			exit(stoi(args[1]));
			exit(0);
		}

		pid_t pid = fork();
		int status;
		switch(pid) {
		case -1:
			perror("fork");
			exit(1);
		case 0:
			if(execvp(args[0], args) == -1) {
				printf("%s: command not found\n", args[0]);
				exit(1);
			}
		default:
			waitpid(pid, &status, 0);
		}

		free(cmd);
	}

	return 0;
}
