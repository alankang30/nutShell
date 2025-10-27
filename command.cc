/*
 * CS252: Shell project
 *
 * Template file.
 * You will need to add more code here to execute the command table.
 *
 * NOTE: You are responsible for fixing any bugs this code may have!
 *
 * DO NOT PUT THIS PROJECT IN A PUBLIC REPOSITORY LIKE GIT. IF YOU WANT 
 * TO MAKE IT PUBLICALLY AVAILABLE YOU NEED TO REMOVE ANY SKELETON CODE 
 * AND REWRITE YOUR PROJECT SO IT IMPLEMENTS FUNCTIONALITY DIFFERENT THAN
 * WHAT IS SPECIFIED IN THE HANDOUT. WE OFTEN REUSE PART OF THE PROJECTS FROM  
 * SEMESTER TO SEMESTER AND PUTTING YOUR CODE IN A PUBLIC REPOSITORY
 * MAY FACILITATE ACADEMIC DISHONESTY.
 */

#include <cstdio>
#include <cstdlib>
#include <unistd.h> 
#include <algorithm> 
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <string.h>
#include <fcntl.h>

#include <iostream>

#include "command.hh"
#include "shell.hh"


pid_t last_bg_pid = -1;
int last_status = 0;

extern int yylex_destroy();

Command::Command() {
    // Initialize a new vector of Simple Commands
    _simpleCommands = std::vector<SimpleCommand *>();

    _outFile = NULL;
    _inFile = NULL;
    _errFile = NULL;
    _background = false;
    _append = false;
}

void Command::insertSimpleCommand( SimpleCommand * simpleCommand ) {
    // add the simple command to the vector
    _simpleCommands.push_back(simpleCommand);
}

void Command::clear() {
    // deallocate all the simple commands in the command vector
    for (auto simpleCommand : _simpleCommands) {
        delete simpleCommand;
    }

    // remove all references to the simple commands we've deallocated
    // (basically just sets the size to 0)
    _simpleCommands.clear();

    if ( _outFile ) {
        delete _outFile;
    }
    _outFile = NULL;

    if ( _inFile ) {
        delete _inFile;
    }
    _inFile = NULL;

    if ( _errFile ) {
        delete _errFile;
    }
    _errFile = NULL;

    _background = false;
    _append = false;
}

void Command::print() {
    printf("\n\n");
    printf("              COMMAND TABLE                \n");
    printf("\n");
    printf("  #   Simple Commands\n");
    printf("  --- ----------------------------------------------------------\n");

    int i = 0;
    // iterate over the simple commands and print them nicely
    for ( auto & simpleCommand : _simpleCommands ) {
        printf("  %-3d ", i++ );
        simpleCommand->print();
    }

    printf( "\n\n" );
    printf( "  Output       Input        Error        Background   Append\n" );
    printf( "  ------------ ------------ ------------ ------------ ------------\n" );
    printf( "  %-12s %-12s %-12s %-12s %-12s\n",
            _outFile?_outFile->c_str():"default",
            _inFile?_inFile->c_str():"default",
            _errFile?_errFile->c_str():"default",
            _background?"YES":"NO",
						_append?"YES":"NO");
    printf( "\n\n" );
}


void Command::execute() {



    // Don't do anything if there are no simple commands
    if ( _simpleCommands.size() == 0 ) {
        Shell::prompt();
        return;
    }

    // Print contents of Command data structure
    //print();

		//save in/out / err
		int tmpin=dup(0);
		int tmpout=dup(1);
		int tmperr=dup(2);

		//set the initial input
		int fdin;
		if (_inFile) {
			fdin = open(_inFile->c_str(), O_APPEND, 0664); // should this be read permissions?
		}
		else {
			// Use default input
			fdin = dup(tmpin);
		}

		// redirect error
		int fderr;
		if (_errFile) {
			if (_append) {
				fderr = open(_errFile->c_str(), O_CREAT | O_APPEND | O_WRONLY, 0664);
			}
			else {
				fderr = open(_errFile->c_str(), O_CREAT | O_TRUNC | O_WRONLY, 0664);
			}
		}
		else {
			fderr = dup(tmperr);
		}

		int ret;
		int fdout;
		int status;
		int numsimplecommands = _simpleCommands.size();
		for(int i = 0; i < numsimplecommands; i++) {
			//redirect input
			dup2(fdin, 0); // redirects stdin to read from fdin. perchance.
			close(fdin);
			//setup output
			if (i == numsimplecommands-1){
				// Last simple command
				if (_outFile){
					if (_append) {
						fdout=open(_outFile->c_str(), O_CREAT | O_APPEND | O_WRONLY, 0664);
					}
					else {
						fdout=open(_outFile->c_str(), O_CREAT | O_TRUNC | O_WRONLY, 0664);
					}
				}
				else {
					// Use default output
					fdout=dup(tmpout);
				}
			}
			else {
				// Not last simple command
				//create pipe
				int fdpipe[2];
				pipe(fdpipe);
				fdout = fdpipe[1];
				fdin = fdpipe[0];
			}// if/else

			 // Redirect output
			dup2(fdout,1);
			close(fdout);
			// Convert SimpleCommand arguments to c_str for execvp
			// convert _simpleCommands[i]->_arguments into a char **
			const char ** args = (const char **)
				malloc((_simpleCommands[i]->_arguments.size()+1)*sizeof(char*));
			for ( unsigned long j=0;j < _simpleCommands[i]->_arguments.size(); j++ ) {
				args[j] = _simpleCommands[i]->_arguments[j]->c_str();
				if (i == numsimplecommands-1 && j == _simpleCommands[i]->_arguments.size() - 1) {
					setenv("_", args[j], 1);
				}

			}

			args[_simpleCommands[i]->_arguments.size()] = NULL;

			extern char **environ;

			// check if it's setenv or unsetenv or cd or source
			// TODO I may have to redirect error in each of these
			if (!strcmp(args[0], "setenv")) {
				setenv(args[1], args[2], 1);
			}
			else if (!strcmp(args[0], "unsetenv")) {
				unsetenv(args[1]);
			}
			else if (!strcmp(args[0], "exit")) {
				if (isatty(0)) {
					printf("                                                          ..\n");
					printf("                               ,,,                         MM .M\n");
					printf("                           ,!MMMMMMM!,                     MM MM  ,.\n");
					printf("   ., .M                .MMMMMMMMMMMMMMMM.,          'MM.  MM MM .M'\n");
					printf(" . M: M;  M          .MMMMMMMMMMMMMMMMMMMMMM,          'MM,:M M'!M'\n");
					printf(";M MM M: .M        .MMMMMMMMMMMMMMMMMMMMMMMMMM,         'MM'...'M\n");
					printf(" M;MM;M :MM      .MMMMMMMMMMMMMMMMMMMMMMMMMMMMMM.       .MMMMMMMM\n");
					printf(" 'M;M'M MM      MMMMMM  MMMMMMMMMMMMMMMMM  MMMMMM.    ,,M.M.'MMM'\n");
					printf("  MM'MMMM      MMMMMM @@ MMMMMMMMMMMMMMM @@ MMMMMMM.'M''MMMM;MM'\n");
					printf(" MM., ,MM     MMMMMMMM  MMMMMMMMMMMMMMMMM  MMMMMMMMM      '.MMM\n");
					printf(" 'MM;MMMMMMMM.MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM.      'MMM\n");
					printf("  ''.'MMM'  .MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM       MMMM\n");
					printf("   MMC      MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM.      'MMMM\n");
					printf("  .MM      :MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM''MMM       MMMMM\n");
					printf("  MMM      :M  'MMMMMMMMMMMMM.MMMMM.MMMMMMMMMM'.MM  MM:M.    'MMMMM\n");
					printf(" .MMM   ...:M: :M.'MMMMMMMMMMMMMMMMMMMMMMMMM'.M''   MM:MMMMMMMMMMMM'\n");
					printf("AMMM..MMMMM:M.    :M.'MMMMMMMMMMMMMMMMMMMM'.MM'     MM''''''''''''\n");
					printf("MMMMMMMMMMM:MM     'M'.M'MMMMMMMMMMMMMM'.MC'M'     .MM\n");
					printf(" '''''''''':MM.       'MM!M.'M-M-M-M'M.'MM'        MMM\n");
					printf("            MMM.            'MMMM!MMMM'            .MM\n");
					printf("             MMM.             '''   ''            .MM'\n");
					printf("              MMM.                               MMM'\n");
					printf("               MMMM            ,.J.JJJJ.       .MMM'\n");
					printf("                MMMM.       'JJJJJJJ'JJJM   CMMMMM\n");
					printf("                  MMMMM.    'JJJJJJJJ'JJJ .MMMMM'\n");
					printf("                    MMMMMMMM.'  'JJJJJ'JJMMMMM'\n");
					printf("                      'MMMMMMMMM'JJJJJ JJJJJ'\n");
					printf("                         ''MMMMMMJJJJJJJJJJ'\n");
					printf("                                 'JJJJJJJJ'\n\n");
					printf("                                 BYE BYE!!!!!!!\n\n");
				}			
				close(tmpin);
				close(tmpout);
				close(tmperr);
				close(fderr); 
				clear();
				free(args);
				//free();
				yylex_destroy();
				exit(0);
			}
			else if (!strcmp(args[0], "cd")) {
				//printf("cd\n");
				if (args[1] != NULL) {
					//printf("cd %s\n", args[1]);
					int ret = chdir(args[1]);
					if (ret < 0) {
						fprintf(stderr, "cd: can't cd to %s\n", args[1]);
					}
				}
				else {
					chdir(getenv("HOME"));
				}
			}
			else if (!strcmp(args[0], "source")) {
				//printf("source\n");
			}
			else {
				// Create child process only if it's not an environ thingy but printenv can be a child
				ret=fork();
				if (ret == 0) {
					// child

					// redirect stderr to fderr
					dup2(fderr, 2);

					if (!strcmp(args[0], "printenv")) {
						// print the env
						char** cur_str = environ;
						while(cur_str != NULL && *cur_str != NULL) {
							printf("%s\n", *cur_str);
							cur_str++;
						}
						exit(0);
					}

					execvp(args[0], (char* const*)args);
					perror("execvp");
					exit(1);
				}
			}
			free(args);
		} // for

		//restore in/out defaults
		dup2(tmpin,0);
		dup2(tmpout,1);
		dup2(tmperr,2);
		close(tmpin);
		close(tmpout);
		close(tmperr);
		close(fderr);
		close(fdin);

		if (!_background) {
			// Wait for last command
			waitpid(ret, &status,0 );

			int exit_code = WEXITSTATUS(status); //printf("Process exited with status: %d\n", exit_code);
			last_status = exit_code;
			std::string * temp_str = new std::string(std::to_string(last_status)); 
			char* last_stat = strdup(temp_str->c_str());
			setenv("?", last_stat, 1);
			free(last_stat);
			delete temp_str;
		}
		else {
			last_bg_pid = ret;
			std::string * temp_str = new std::string(std::to_string(last_bg_pid)); 
			char* bg_pid = strdup(temp_str->c_str());
			setenv("!", bg_pid, 1);
			free(bg_pid);
			delete temp_str;
		}


    // Clear to prepare for next command
    clear();

    // Print new prompt
    Shell::prompt();
}

SimpleCommand * Command::_currentSimpleCommand;
