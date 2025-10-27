#include <cstdio>
#include <unistd.h>
#include <signal.h>
#include <stdlib.h>
#include <limits.h>
#include <string.h>
#include <sys/wait.h>
#include <sys/types.h>

#include "shell.hh"

int yyparse(void);

void Shell::prompt() {
	if (isatty(0)) {
		printf("myshell>");
		fflush(stdout);
	}
}

extern "C" void disp( int sig )
{
	printf("\n"); // print a newline
	Shell::prompt();
}

extern "C" void zombieHandler( int sig )
{
	int pid=1;
	while (pid > 0) {
		pid = waitpid(-1, NULL, 0);
		//printf("%d exited\n", pid);
	}
	// check if it's one of the background pids
}


int main(int argc, char** argv) {
	//args = argv;

	// in case shell id hasn't been gotten yet
	char path[1000] = {0};
	realpath(argv[0], path);
	setenv("SHELL", path, 1);

	struct sigaction signalAction;
	signalAction.sa_handler = disp;
	sigemptyset(&signalAction.sa_mask);
	signalAction.sa_flags = SA_RESTART;
	int error =
		sigaction(SIGINT, &signalAction, NULL );

	// handle the zombies
	struct sigaction zombieAction;
	zombieAction.sa_handler = zombieHandler;
	sigemptyset(&zombieAction.sa_mask);
	zombieAction.sa_flags = SA_RESTART;
	int errorZombie = 
		sigaction(SIGCHLD, &zombieAction, NULL);
	/*
		*/

  Shell::prompt();
  yyparse();
}

Command Shell::_currentCommand;
