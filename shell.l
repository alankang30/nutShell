
/*
 *
 * CS-252 
 * shell.l: lexical analyzer for shell
 * You have to extend it.
 *
 */

%{

#include <cstring>
#include <string.h>
#include <iostream>
#include <sys/types.h>
#include <unistd.h>
#include "y.tab.hh"

extern "C" char * read_line();

int mygetc(FILE * f) {
	static char *p;
	char ch;

	if (!isatty(0)) {
		// stdin not a tty. Call real getc
		return getc(f);
	}

	// stdin is a tty. Call our read_line.
	if (p == NULL || *p == 0) {
		char * s = read_line();
		p = s;
	}

	ch = *p;
	p++;

	return ch;
}

#undef getc
#define getc(f) mygetc(f)

static  void yyunput (int c,char *buf_ptr  );
void myunputc(int c) {
  unput(c);
}

%}

%option noyywrap

/* src state used for getting source file */
%x src
%%
source	 BEGIN(src);
<src>[ \t]*      /* eat the whitespace */
<src>[^ \t\n]+   { /* got the include file name */
	yyin = fopen( yytext, "r" );


	yypush_buffer_state(yy_create_buffer( yyin, YY_BUF_SIZE ));

	BEGIN(INITIAL);
}

<<EOF>> {
	yypop_buffer_state();

	if ( !YY_CURRENT_BUFFER )
	{
		yyterminate();
	}
}
"&" {
	return AMPERSAND;
}

\n {
  return NEWLINE;
}


[ \t] {
  /* Discard spaces and tabs */
}

">" {
  return GREAT;
}

">>" {
  return GREATGREAT;
}

"<" {
  return LESS;
}


">&" {
  return GREATAMPERSAND;
}

">>&" {
  return GREATGREATAMPERSAND;
}

"2>" { // whatever 2 is
  return TWOLESS;
}
"|" {
	return PIPE;
}



`.*` {
	//printf("subshell with arg %s\n", yytext);
	int pin[2];
	int pout[2];
	pipe(pin);
	pipe(pout);

	pid_t ret = fork();

	if (ret == 0) { // child
		dup2(pin[0], 0);
		close(pin[1]); //unused

		dup2(pout[1], 1);
		close(pout[0]); //unused

		execl("/proc/self/exe", "shell", NULL);
		perror("execl");
		exit(1);
	}

	close(pin[0]); 
	close(pout[1]);

	// send
	std::string temp(yytext);
	temp = temp.substr(2, temp.length() - 3); // take away the $( and the )
	char *command = strdup(temp.c_str());

	//printf("command: %s\n", command);

	write(pin[1], command, strlen(command));
	write(pin[1], "\n", 1);

	write(pin[1], "exit", 4);
	write(pin[1], "\n", 1);

	close(pin[1]);


	char *buf = (char*) malloc(2000);
	int len = read(pout[0], buf, 1999);
	close(pout[0]);
	buf[len] = '\0'; // null term
	//int buf_len = strlen(buf);


	// iterate thru buf backward
	for (int i = strlen(buf) - 1; i >= 0; i--){
		if (buf[i] == '\n') {
			myunputc(' ');
		}
		else {
			myunputc(buf[i]);
		}
	}

	free(buf);
	free(command);
}



\$\(.*\) {
	//printf("subshell with arg %s\n", yytext);
	int pin[2];
	int pout[2];
	pipe(pin);
	pipe(pout);

	pid_t ret = fork();

	if (ret == 0) { // child
		dup2(pin[0], 0);
		close(pin[1]); //unused

		dup2(pout[1], 1);
		close(pout[0]); //unused

		execl("/proc/self/exe", "shell", NULL);
		perror("execl");
		exit(1);
	}

	close(pin[0]); 
	close(pout[1]);

	// send
	std::string temp(yytext);
	temp = temp.substr(2, temp.length() - 3); // take away the $( and the )
	char *command = strdup(temp.c_str());

	//printf("command: %s\n", command);

	write(pin[1], command, strlen(command));
	write(pin[1], "\n", 1);

	write(pin[1], "exit", 4);
	write(pin[1], "\n", 1);

	close(pin[1]);


	char *buf = (char*) malloc(2000);
	int len = read(pout[0], buf, 1999);
	close(pout[0]);
	buf[len] = '\0'; // null term
	//int buf_len = strlen(buf);


	// iterate thru buf backward
	for (int i = strlen(buf) - 1; i >= 0; i--){
		if (buf[i] == '\n') {
			myunputc(' ');
		}
		else {
			myunputc(buf[i]);
		}
	}

	free(buf);
	free(command);
}

\".*\" { // a string of characters surrounded by quotes
	std::string temp(yytext); // initializes yytext to use

	//temp = temp.substr(1, temp.length() - 2);
  //yylval.cpp_string = new std::string(temp);

	// escape characters
	std::string result;
	for (int i = 1; yytext[i]!='\"'; i++) {
		if (yytext[i] == '\\' && yytext[i+1] != '\0') i++; /* skip \ */
		result += yytext[i];
	}
  yylval.cpp_string = new std::string(result);
	return WORD;
}

~[^ \n\t]* {
	//printf("yytext = %s\n", yytext);
	std::string final_str; 

	// if it's just a ~, then 
	if (strlen(yytext) == 1) {
		//printf("just 1!\n");
		final_str = std::string(getenv("HOME"));
		//printf("final_str: %s\n", final_str.c_str());
	}
	else {
		//char* slash = strchr(yytext, '\\');

		char* y = yytext;
		y++; // skip de ~

		final_str += "/homes/";

		while (*y != 0) {
			final_str += *y;
			y++;
		}

		//char buf[1024] = {0};

		// read up until the /, putting into buf, and get their home
		//if (slash) { } else { }
	}


  yylval.cpp_string = new std::string(final_str);
  return WORD;
}


([^ \t\n\|\<\>]+|\\.)+  { // word

  /* Assume that file names have only alpha chars */
	std::string result;
	for (int i = 0; yytext[i]!='\0'; i++) {
		if (yytext[i] == '\\' && yytext[i+1] != '\0') {
			if (yytext[i+1] == 'n') {
				result += '\n';
			}
			else if (yytext[i+1] == 't') {
				result += '\t';
			}
			else if (yytext[i+1] == '\\') {
				result += '\\';
			}
			else {
				result += yytext[i+1];
			}
			i++; /* skip \ */
		}
		else {
			result += yytext[i];
		}
	}

	// now the string is processed without any escape chars
	// process environment variables

	//printf("escaped string: %s\n", result.c_str());
	std::string final_str; 
	char buffer[1000] = {0};
	int buf_idx = 0;

	char *ptr = &result[0];

	// iterate thru each char in result.
	while (*ptr != '\0') {

		// if the ${ is encountered, iterate until } is found. keep each 
		// char in a buffer, and search for the environmental variable that matches.
		if (*ptr == '$' && *(ptr + 1) == '{') {
			ptr +=2; //now pointer is at the starting char of the environment var


			while (*ptr != '}' && * ptr != '\0') {
				buffer[buf_idx] = *ptr;
				ptr++;
				buf_idx++;
			}
			buffer[buf_idx] = '\0';

			// incase pid hasn't been gotten yet
			std::string * temp_str = new std::string(std::to_string(getpid())); 
			char* pid = strdup(temp_str->c_str());
			setenv("$", pid, 1);
			free(pid);
			delete temp_str;


			// buffer now stores the environment variable name
			// get the correct environment variable
			char *value = getenv(buffer);
			char *end = value + strlen(value);

			// add the buffer to the final string
			while (value < end) {
				final_str += *value;
				value++;
			}
			// clear the buffer for the next env variable
			buf_idx = 0; // basically jsut start writing to the buffer at the beginning again.
		}
		else {
			final_str += *ptr;
		}

		ptr++;

	}

  yylval.cpp_string = new std::string(final_str);
  return WORD;
}

