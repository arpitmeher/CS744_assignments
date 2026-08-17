#include <stdio.h>
#include <sys/types.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>

#define MAX_INPUT_SIZE 1024
#define MAX_TOKEN_SIZE 64
#define MAX_NUM_TOKENS 64

/* Splits the string by space and returns the array of tokens
 *
 */
char **tokenize(char *line)
{
	char **tokens = (char **)malloc(MAX_NUM_TOKENS * sizeof(char *));
	char *token = (char *)malloc(MAX_TOKEN_SIZE * sizeof(char));
	int i, tokenIndex = 0, tokenNo = 0;

	for (i = 0; i < strlen(line); i++)
	{

		char readChar = line[i];

		if (readChar == ' ' || readChar == '\n' || readChar == '\t')
		{
			token[tokenIndex] = '\0';

			//prevent storing empty strings as tokens
			if (tokenIndex != 0)
			{
				tokens[tokenNo] = (char *)malloc(MAX_TOKEN_SIZE * sizeof(char));
				strcpy(tokens[tokenNo++], token);
				tokenIndex = 0;
			}
		}
		else
		{
			token[tokenIndex++] = readChar;
		}
	}

	free(token);
	tokens[tokenNo] = NULL;
	return tokens;
}

void check_background_processes(){
	//if needed to print status
	int status;
	pid_t pid;

	while((pid = waitpid(-1, &status, WNOHANG)) > 0){
		printf("Shell: Background process finished : [PID: %d]\n", pid);
	}
}

void free_tokens(char **tokens) {
	if(tokens == NULL) return;
	for(int i=0; tokens[i] != NULL; i++){
		free(tokens[i]);
	}
	free(tokens);
}

pid_t foreground_pid = -1;

void ctrlc_handler(int signal){
	if(foreground_pid > 0){
		kill(-foreground_pid,SIGINT);
	}
}
int main(int argc, char *argv[])
{
	char line[MAX_INPUT_SIZE];
	char **tokens;
	int i;
	pid_t background_pids[64];
	int background_count = 0;

	if(signal(SIGINT, ctrlc_handler) == SIG_ERR){
		perror("Signal Error");
		exit(1);
	}
	

	while (1)
	{
		//cleaning up zombie process before next prompt
		check_background_processes();
		

		// bzero: initialize the line array with 0, to avoid garbage values
		bzero(line, sizeof(line));

		//shell show current working directory
		char cwd[256];
		printf("%s$ ", getcwd(cwd, 256));


		scanf("%[^\n]", line);
		getchar();

		/* END: TAKING INPUT */

		line[strlen(line)] = '\n'; // terminate with new line
		tokens = tokenize(line);

		//empty command
		if(tokens[0] == NULL){
			continue;
		}

		//exit
		if(strcmp(tokens[0], "exit") == 0){
			//Kill all background processes
			for(i=0; i < background_count; i++){
				kill(background_pids[i], SIGKILL);
			}

			// Freeing the allocated memory
			free_tokens(tokens);
			break;
		}

		//cd
		if(strcmp(tokens[0], "cd") == 0){
			if(tokens[2] != NULL){
				printf("cd: too many arguements");
			}
			else if(tokens[1] == NULL){
				if(chdir(getenv("HOME")) != 0){
					printf("cd error");
				}
			}
			else{
				if(chdir(tokens[1]) != 0){
					printf("cd: %s: No such file or directory", tokens[1]);
				}
			}

			free_tokens(tokens);
			continue;
		}

		//indicate if background process 
		int background = 0;
		char* last_token = tokens[0];
		int i = 0;
		while(tokens[i] != NULL){
			last_token = tokens[i++];
		}

		if(strcmp(last_token, "&") == 0){
			background = 1;
			free(tokens[i - 1]);
			tokens[i-1] = NULL;
		}

		pid_t pid = fork();

		if(pid < 0){
			perror("Fork Error");
			exit(1);
		}
		//child process
		else if(pid == 0){

			//change process group ID to child's PID
			//so that signals can be sent to the entire process group
			if(setpgid(0,0) < 0){
				perror("setpgid error");
				exit(3);
			}

			if (signal(SIGINT, SIG_DFL) == SIG_ERR) {
                perror("Signal Error in child");
                exit(4);
            }

			execvp(tokens[0], tokens);

			perror("Exec Error");
			exit(2);
		}
		//parent process
		else{
			if(background){
				background_pids[background_count++] = pid;
			}
			else{
				foreground_pid = pid;
				int status;
				waitpid(-1, &status, 0);

				if(WIFEXITED(status)){
					int exit_code = WEXITSTATUS(status);

					//print exit status only if error occurs.
					if(exit_code != 0){
						printf("EXITSTATUS: %d", exit_code);
					}
					
				}
				else{
					printf("\nChild terminated abnormally.\n");
				}

				foreground_pid = -1;
			}
		}

		// Freeing the allocated memory
		free_tokens(tokens);
	}
	return 0;
}
