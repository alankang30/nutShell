
/*
 * CS-252
 * shell.y: parser for shell
 *
 * This parser compiles the following grammar:
 *
 *	cmd [arg]* [> filename]
 *
 * you must extend it to understand the complete shell grammar
 *
 */

%code requires 
{
#include <string>

#if __cplusplus > 199711L
#define register      // Deprecated in C++11 so remove the keyword
#endif
}

%union
{
  char        *string_val;
  // Example of using a c++ type in yacc
  std::string *cpp_string;
}

%token <cpp_string> WORD
%token NOTOKEN GREAT NEWLINE PIPE GREATAMPERSAND LESS TWOLESS GREATGREAT GREATGREATAMPERSAND AMPERSAND

%{
//#define yylex yylex
#include <cstdio>
#include <regex.h>
#include <string.h>
#include <sys/types.h>
#include <dirent.h>
#include <vector>
#include <algorithm>
#include "shell.hh"

void yyerror(const char * s);
int expandWildcards(const char * , const char * s);
int yylex();

%}

%%

goal:
  commands
  ;

commands:
  command
  | commands command
  //| commands AMPERSAND NEWLINE command
  ;

command: simple_command
       ;

simple_command:	
  pipe_list iomodifier_opt_list background_opt NEWLINE {
    //printf("   Yacc: Execute command\n");
		//std::sort(Shell::_currentCommand._simpleCommands.begin(), Shell::_currentCommand._simpleCommands.end());
    Shell::_currentCommand.execute();
  }
  | NEWLINE 
  | error NEWLINE { yyerrok; }
  ;

pipe_list:
	pipe_list PIPE command_and_args
	| command_and_args
	;


command_and_args:
  command_word argument_list {
		//printf("got command %s with arg %s\n", $1->c_str(), $2->c_str());
    Shell::_currentCommand.
    insertSimpleCommand( Command::_currentSimpleCommand );
  }
  ;

argument_list:
  argument_list argument
  | /* can be empty */
  ;

iomodifier_opt_list:
	iomodifier_opt_list iomodifier_opt
	| /* can be empty */
	;

argument:
  WORD {
    //printf("   Yacc: insert argument \"%s\"\n", $1->c_str());
    //Command::_currentSimpleCommand->insertArgument( $1 );
		const char* prefix = "";
		int num = expandWildcards(prefix, $1->c_str());
		if (num == 0) {
			// no wildcard matches
			Command::_currentSimpleCommand->insertArgument( $1 );
		}
		//Shell::_currentCommand.sort();
  }
  ;

command_word:
  WORD {
    //printf("   Yacc: insert command \"%s\"\n", $1->c_str());
    Command::_currentSimpleCommand = new SimpleCommand();
    Command::_currentSimpleCommand->insertArgument( $1 );
  }
  ;

iomodifier_opt:
  GREAT WORD {
    //fprintf(stdout, "   Yacc: insert output \"%s\"\n", $2->c_str());
		//std::string *out($2->c_str());
		//std::string *file = 
		if (Shell::_currentCommand._outFile == NULL) {
			Shell::_currentCommand._outFile = new std::string($2->c_str());
		delete $2;
		}
		else {
			printf("Ambiguous output redirect.\n");
		}
  }
	| GREATAMPERSAND WORD {
	// redirect both stdout and stderr to the specified file
    //fprintf(stdout, "   Yacc: insert output and stderr \"%s\"\n", $2->c_str());
		if (Shell::_currentCommand._errFile == NULL && Shell::_currentCommand._outFile == NULL) {
    Shell::_currentCommand._outFile = new std::string($2->c_str());
    Shell::_currentCommand._errFile = new std::string($2->c_str());
		delete $2;
		}
		else {
			printf("Ambiguous output redirect.\n");
		}

	}
	| LESS WORD {
	// use file as input
    //fprintf(stdout, "   Yacc: insert input \"%s\"\n", $2->c_str());
    Shell::_currentCommand._inFile = new std::string($2->c_str());
		delete $2;
	}
	| TWOLESS WORD {
	// redirect stderr to the specified file
    //fprintf(stdout, "   Yacc: insert output of stderr to \"%s\"\n", $2->c_str());
		if (Shell::_currentCommand._errFile == NULL) {
    Shell::_currentCommand._errFile = new std::string($2->c_str());
		delete $2;
		}
		else {
			printf("Ambiguous output redirect.\n");
		}
	}
	| GREATGREAT WORD {
	// append to the specified file 
    //fprintf(stdout, "   Yacc: insert output append \"%s\"\n", $2->c_str());
		if (Shell::_currentCommand._outFile == NULL) {
			Shell::_currentCommand._outFile = new std::string($2->c_str());
    Shell::_currentCommand._append = true;
		delete $2;

		}
		else {
			printf("Ambiguous output redirect.\n");
		}
	}
	| GREATGREATAMPERSAND WORD {
	// append both stdout and stderr to the specified file 
    //fprintf(stdout,"   Yacc: append output and errors \"%s\"\n", $2->c_str());
		if (Shell::_currentCommand._errFile == NULL && Shell::_currentCommand._outFile == NULL) {
    Shell::_currentCommand._outFile = new std::string($2->c_str());
    Shell::_currentCommand._errFile = new std::string($2->c_str());
		delete $2;
    Shell::_currentCommand._append = true;
		}
		else {
			printf("Ambiguous output redirect.\n");
		}
	}
  ;

background_opt:
  
	AMPERSAND {
    //fprintf(stdout,"   Yacc: run in background\n");
    Shell::_currentCommand._background = true;
	}
	|/* can be empty */ 
%%

void
yyerror(const char * s)
{
  fprintf(stderr,"%s", s);
}

int expandWildcards(const char* prefix, const char* suffix) {

	int count = 0;
	//char* arg = (char *) suffix;
	//printf("expanding prefix: %s, suffix: %s\n", prefix, suffix);

	if (suffix[0] == 0) {
		// suffix is empty. Put prefix in argument.
		prefix++;
		Command::_currentSimpleCommand->insertArgument(new std::string(prefix));
		return count+1;
	}

	// Obtain the next component in the suffix
	// Also advance suffix.
	char * s = (char *) strchr(suffix, '/');
	char component[2000];
	if (s!=NULL){ // Copy up to the first “/”
		strncpy(component, suffix, s-suffix);
		component[s-suffix] = '\0';
		suffix = s + 1;
	}
	else { // Last part of path. Copy whole thing.
		strcpy(component, suffix);
		suffix = suffix + strlen(suffix);
	}

	// component now holds suffix until the first '/'

	// Now we need to expand the component
	char newPrefix[2000];

	//if ( component does not have ‘*’ or ‘?’) {
	if (!strchr(component, '*') && !strchr(component, '?')) {

		sprintf(newPrefix,"%s/%s", prefix, component);

		count += expandWildcards(newPrefix, suffix);
		return count;
	}
	// Component has wildcards
	// Convert component to regular expression
	char * reg = (char*)malloc(2*strlen(component) + 10);
	char * c = component;
	char * r = reg;
	*r = '^'; r++; // match beginning of line
	while (*c) {
		if (*c == '*') { *r='.'; r++; *r='*'; r++; }
		else if (*c == '?') { *r='.'; r++;}
		else if (*c == '.') { *r='\\'; r++; *r='.'; r++;}
		else { *r=*c; r++;}
		c++;
	}
	*r='$'; r++; *r=0; // match end of line and add null char

	// 2.  compile regular expression. see lab3-src/regular.cc
	/*
	char * expbuf = compile(...)
	*/

	char * dir_name;
	regex_t re;	

	int result = regcomp( &re, reg,  REG_EXTENDED|REG_NOSUB);
	free(reg);
	if (result != 0) {perror("regcomp");}


	// List directory and add as arguments the entries
	// that match the regular expression
	DIR * dir;
	// If prefix is empty then list current directory
	if (prefix[0] == 0) {
		dir = opendir(".");
		//printf("opening dir_name .\n");
	} else {
		dir_name = (char*) prefix;
		//printf("opening dir_name %s\n", dir_name);
		dir = opendir(dir_name);
	}
	if (dir == NULL) {
	/*
		printf("ts null\n");
		perror("opendir");
		*/
		return count;
	}

	struct dirent * ent;
	regmatch_t match;
	std::vector<std::string> wildcard_args;

	// Now we need to check what entries match
	while ((ent = readdir(dir))!= NULL) {
	//printf("got an ent! %s\n", ent->d_name);
		// Check if name matches
		if (regexec( &re, ent->d_name, 1, &match, 0 ) == 0) {
	//printf("match! %s\n", ent->d_name);
			const char * matchResult = "MATCHES";
			if ( result != 0 ) {
				matchResult = "DOES NOT MATCH";
			}

			// not a hidden file
			if (ent->d_name[0] != '.')  {
				//wildcard_args.push_back(std::string(ent->d_name));

				// Entry matches. Add name of entry
				// that matches to the prefix and
				// call expandWildcard(..) recursively
				wildcard_args.push_back(ent->d_name);

				//printf("newPrefix=%s\n", newPrefix);
			}
			else {
				//we're looking for hidden files? i'm not sure if this is gonna work
				if (component[0] == '.') {
					
					// Entry matches. Add name of entry
					// that matches to the prefix and
					// call expandWildcard(..) recursively
					wildcard_args.push_back(ent->d_name);
				}
			}
		}
	}
	regfree(&re);
	std::sort(wildcard_args.begin(), wildcard_args.end());
	for (std::string arg : wildcard_args) {
		sprintf(newPrefix,"%s/%s", prefix, arg.c_str());
		count++;
		count += expandWildcards(newPrefix,suffix);
	}


	//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ old code below
	/*

	
	std::sort(wildcard_args.begin(), wildcard_args.end());
	for (std::string arg : wildcard_args) {
		Command::_currentSimpleCommand->insertArgument(new std::string(arg));
	}
	*/
	
	closedir(dir);
	return count;
}


#if 0
main()
{
  yyparse();
}
#endif
