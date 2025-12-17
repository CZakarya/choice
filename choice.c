#include <stdlib.h>
#include <string.h>
#include <argp.h>
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>


const char * program_version = "choice v1.0.0";

const char * program_bug_address = "<zakarya@colormatic.org>";

static char doc[] = "Choice: a program to manually sort a text file into piles."
	"\n\nUse left and right arrow keys to select which output file to send the current line to.";

static char args_doc[] = "pile1 pile2";

static struct argp_option options[] = {
	{"help",      'h', 0,      0, "Show this message"},
	{"version",   'v', 0,      0, "Show version information"},
	{"usage",     '#', 0,      0, "Show usage information"},
	{"input",     'i', "FILE", 0, "Get input from FILE instead of stdin"},
	{"separator", 's', "CHAR", 0, "Separate on <CHAR> instead of \\n (only accepts one character, if a string is given it will use the first character)"},
	{"command",   'x', "CMD",  0, "Execute a command with the current line as the last argument (WARNING: THIS IS NOT SANITIZED)"},
	{"numbers",   'n', 0,      0, "Print line numbers from input"},
	{"clear",     'c', 0,      0, "Clear the terminal between every choice"},
	{"flush",     'f', 0,      0, "Write to the pile after every choice"},
	{"quiet",     'q', 0,      0, "Don't print lines (works well with --command)"},
	{0},
};

struct arguments {
	char * args[2];
	size_t numbers;
	size_t clear;
	size_t flush;
	size_t quiet;
	char * input_file;
	char separator;
	char * command;
};


static error_t parse_opt(int key, char * arg, struct argp_state * state) {
	struct arguments * arguments = state->input;

	switch (key) {
		case 'h':
			argp_state_help(state, state->out_stream, ARGP_HELP_STD_HELP);
			break;
		case '#':
			argp_state_help(state, state->out_stream, ARGP_HELP_USAGE | ARGP_HELP_EXIT_OK);
			break;
		case 'v':
			// This call to fprintf is safe; state->out_stream does not have a limit.
			fprintf(state->out_stream, "%s\n", program_version);
			exit(0);
			break;
		case 'n':
			arguments->numbers = 1;
			break;
		case 'c':
			arguments->clear = 1;
			break;
		case 'f':
			arguments->flush = 1;
			break;
		case 'q':
			arguments->quiet = 1;
			break;
		case 'i':
			arguments->input_file = arg;
			break;
		case 's':
			arguments->separator = arg[0];
			break;
		case 'x':
			arguments->command = arg;
		case ARGP_KEY_ARG:
			if (state->arg_num >= 2)
				argp_usage(state);
			arguments->args[state->arg_num] = arg;
			break;
		case ARGP_KEY_END:
			if (state->arg_num < 2)
				argp_usage(state);
			break;

		default:
			return ARGP_ERR_UNKNOWN;
	}

	return 0;
}
static struct argp argp = { options, parse_opt, args_doc, doc };

void clear() {
	system("clear");
}

int key_input() {
	int ttyfd = open("/dev/tty", O_RDWR);
	if (ttyfd < 0) {
		perror("open /dev/tty");
		exit(1);
	}

	struct termios oldt, newt;
	if (tcgetattr(ttyfd, &oldt) < 0) {
		perror("tcgetattr");
		close(ttyfd);
		exit(1);
	}

	newt = oldt;
	newt.c_lflag &= ~(ICANON | ECHO);
	newt.c_cc[VMIN] = 1;
	newt.c_cc[VTIME] = 0;

	if (tcsetattr(ttyfd, TCSANOW, &newt) < 0) {
		perror("tcsetattr");
		tcsetattr(ttyfd, TCSANOW, &oldt);
		close(ttyfd);
		exit(1);
	}

	int input = 0;

	for (;;) {
		unsigned char buf[3];
		ssize_t n = read(ttyfd, buf, 1);
		if (n <= 0) break;
		if (buf[0] == 27) {
			n = read(ttyfd, buf+1, 2);
			if (n <= 0) break;
			if (buf[1] == '[') {
				if (buf[2] == 'D') { input = 1; break; } // Left arrow
				if (buf[2] == 'C') { input = 2; break; } // Right arrow
			}
		}
		else if (buf[0] == 'q') break;
	}

	tcsetattr(ttyfd, TCSANOW, &oldt);
	close(ttyfd);
	
	return input;
}

int main(int argc, char * argv[]) {
	struct arguments arguments;

	arguments.numbers = 0;
	arguments.clear = 0;
	arguments.flush = 0;
	arguments.quiet = 0;
	arguments.input_file = "-";
	arguments.separator = '\n';
	arguments.command = "";

	argp_parse(&argp, argc, argv, ARGP_NO_HELP, 0, &arguments);

	char * line = NULL;
	unsigned long len = 0;
	long nread;
	unsigned long lineno = 1;

	FILE * inbuffer = NULL;
	FILE * pile1 = fopen(arguments.args[0], "a");
	FILE * pile2 = fopen(arguments.args[1], "a");

	size_t eq = strcmp(arguments.input_file, "-");
	if (eq == 0) {
		inbuffer = stdin;
	}
	else {
		inbuffer = fopen(arguments.input_file, "r");
		if (!inbuffer) {
			perror(arguments.input_file);
			return 1;
		}
	}
	
	while ((nread = getdelim(&line, &len, arguments.separator, inbuffer)) != -1) {
		if (arguments.clear) clear();
	
		if (!arguments.quiet) {
			if (nread > 0 && line[nread-1] == '\n') line[nread-1] = '\0';
			if (arguments.numbers) {
				printf("%lu. %s\n", lineno++, line);
			}
			else {
				printf("%s\n", line);
				lineno++;
			}
		}

		if (arguments.command[0] != '\0') { // String is not empty
			// This is for bounds checking, it doesn't need to be bounds-checked itself
			size_t needed = snprintf(NULL, 0, "%s %s", arguments.command, line) + 1;
			char * full_command = malloc(needed);
			if (!full_command) {
				perror("malloc");
				return 1;
			}
			// This call to snprintf is bounds-checked in the previous lines, it's safe.
			snprintf(full_command, needed, "%s %s", arguments.command, line);
			system(full_command); // This is unsafe, it allows arbitrary code execution if you input a creepy file
			free(full_command);
		}

		int input = key_input();

		switch (input) {
			case 1:
				fprintf(pile1, "%s%c", line, '\n');
				break;
			case 2:
				fprintf(pile2, "%s%c", line, '\n');
				break;

			default:
				break;
		}
		
		if (arguments.flush) {
			switch (input) {
				case 1:
					fflush(pile1);
					break;
				case 2:
					fflush(pile2);
					break;

				default:
					break;
			}
		}
	}

	if (arguments.clear) clear();

	free(line);
	fclose(inbuffer);

	return 0;
}
