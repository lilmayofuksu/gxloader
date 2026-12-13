#include "stdio.h"
#include "string.h"

#include "config.h"
#include "gx_api.h"
#include "bootmenu.h"

#include "commands.h"
#include "bootconfig.h"

COMMAND(help, command_new_help, "[command] -- Displays help text");
void command_new_help(int argc, const char **argv)
{
	struct bootldr_command *command;
	const char *search;
	if (argc <= 1) { // all help
		command = (struct bootldr_command *)&__commands_begin;
		while (command < (struct bootldr_command *)&__commands_end) {
			printf(command->helpstr);
			printf("\n");
			command++;
		}
	} else {
		if (strcmp(argv[0], "help") == 0 || strcmp(argv[0], "?") == 0) {
			search = argv[1];
		} else {
			search = argv[0];
		}
		command = (struct bootldr_command *)&__commands_begin;
		while (command < (struct bootldr_command *)&__commands_end) {
			if (strcmp(command->cmdstr, search) == 0) {
				printf(command->helpstr);
				printf("\n");
			}
			command++;
		}
	}
}

struct bootldr_command *get_command(const char *cmd)
{
	struct bootldr_command *command = (struct bootldr_command *)&__commands_begin;
	while (command < (struct bootldr_command *)&__commands_end) {
		if (strcmp(cmd, command->cmdstr) == 0 && command->subcmd == NULL) {
			return command;
		}
		command++;
	}
	return NULL;
}

struct bootldr_command *get_sub_command(const char *cmd, const char *subcmd)
{
	struct bootldr_command *command = (struct bootldr_command *)&__commands_begin;
	while (command < (struct bootldr_command *)&__commands_end) {
		if (command->subcmd != NULL && strcmp(cmd, command->cmdstr) == 0 && strcmp(subcmd, command->subcmd) == 0) {
			return command;
		}
		command++;
	}
	return get_command(cmd);
}

int has_sub_commands(const char *cmd)
{
	struct bootldr_command *command = (struct bootldr_command *)&__commands_begin;
	while (command < (struct bootldr_command *)&__commands_end) {
		if (command->subcmd != NULL && strcmp(cmd, command->cmdstr) == 0) {
			return 1;
		}
		command++;
	}
	return 0;
}

int do_command(int argc, const char **argv)
{
	struct bootldr_command *command = NULL;

	if (strcmp(argv[argc - 1], "?") == 0 ||
			strcmp(argv[argc - 1], "help") == 0 ||
			strcmp(argv[0], "?") == 0 ||
			strcmp(argv[0], "help") == 0)
	{
		printf("Trying to load help...\n");
		command_new_help(argc, argv);
		return 1;
	}

	if (argc >= 2)
		command = get_sub_command(argv[0], argv[1]);
	if (command == NULL) command = get_command(argv[0]);

	if (command != NULL) {
		if (command->cmdfunc != NULL) {
			(*command->cmdfunc)(argc - command->offset, argv + command->offset);
			return 1;
		}
		return 0;
	}
	else {
		if (has_sub_commands(argv[0])) {
			argv[2] = NULL;
			argv[1] = argv[0];
			argv[0] = "help";
			argc = 2;
			command_new_help(argc, argv);
		} else {
			printf("Don't understand command ");
			printf(argv[0]);
			printf("\n");
			return 0;
		}
	}
	return 0;
}

extern int uart_try_getc(char *c);
//////////////////////////////////////////////////////////////////
static int abortboot(int bootdelay)
{
	int abort = 0;
	char tmp;

	if (bootdelay == -1)
		return 1;
	else if (bootdelay == 0)
		return abort;

	printf("Hit any key to stop autoboot:%2d ", bootdelay);
	while ((bootdelay > 0) && (!abort)) {
		int i;

		printf("\b\b\b%2d ", bootdelay);
		--bootdelay;
		for (i=0; !abort && i<100; ++i)
		{
			if(!uart_try_getc(&tmp))
			{
				abort  = 1;          /* don't auto boot  */
				bootdelay = 0;       /* no more delay    */
				uart_try_getc(&tmp); /* consume input */
				break;
			}

			udelay(10000);	// 10000us*100=1s
		}
	}

	puts("\n\n");

	return abort;
}

enum ParseState {
	PS_WHITESPACE,
	PS_TOKEN,
	PS_STRING,
	PS_ESCAPE
};

enum ParseState stackedState;
static void parseargs(char *argstr, int *argc_p, char **argv, char** resid)
{
	// const char *whitespace = " \t";
	int argc = 0;
	char c;
	enum ParseState lastState = PS_WHITESPACE;

	/* tokenize the argstr */
	while ((c = *argstr) != 0) {
		enum ParseState newState;

		if (c == ';' && lastState != PS_STRING && lastState != PS_ESCAPE)
			break;

		if (lastState == PS_ESCAPE) {
			newState = stackedState;
		} else if (lastState == PS_STRING) {
			if (c == '"') {
				newState = PS_WHITESPACE;
				*argstr = 0;
			} else {
				newState = PS_STRING;
			}
		} else if ((c == ' ') || (c == '\t')) {
			/* whitespace character */
			*argstr = 0;
			newState = PS_WHITESPACE;
		} else if (c == '"') {
			newState = PS_STRING;
			*argstr = 0;
			argv[argc++] = argstr + 1;
		} else if (c == '\\') {
			stackedState = lastState;
			newState = PS_ESCAPE;
		} else {
			/* token */
			if (lastState == PS_WHITESPACE) {
				argv[argc++] = argstr;
			}
			newState = PS_TOKEN;
		}

		lastState = newState;
		argstr++;
	}

	argv[argc] = NULL;
	if (argc_p != NULL)
		*argc_p = argc;

	if (*argstr == ';') {
		*argstr++ = '\0';
	}
	*resid = argstr;
}

void exec_string(char *buf)
{
	int argc;
	char *argv[128];
	char*	resid;
	int *status = (int*)(SRAMBASE + 0x400);

	while (*buf) {
		memset(argv, 0, sizeof(argv));
		parseargs(buf, &argc, argv, &resid);
		if (argc > 0) {
			*status = 0xA5A55A5A;
			do_command(argc, (const char **)argv);
			*status = 0x5A5AA5A5;
		} else {
			exec_string("help");
		}
		buf = resid;
	}
}

char show_prompt = '1';

static void do_extern_cmd(void)
{
	char *auto_cmd;
	const char *extern_cmd = "extern_cmd";

	auto_cmd = (char *)(SRAMBASE + 0x200);

	if (strncmp(auto_cmd, extern_cmd, strlen(extern_cmd)) == 0) {
		printf("auto_cmd= %s\n", auto_cmd);
		auto_cmd += strlen(extern_cmd) + 1;
		show_prompt = '0';
		exec_string(auto_cmd);
	}
}

int bootmenu(void)
{
	char *cmd;

	command_init();
	do_extern_cmd(); // run extern command, by jboot

	// add for gdb debug to transfer cmdline
	unsigned int bootstr_cmdline[2048/4] = {0};
	extern void create_cmdline(const char*buf);
	create_cmdline((const char*)bootstr_cmdline);

	// if not abort run default command
	if (abortboot(g_bootconfig.delay) == 0)
		exec_string(g_bootconfig.autocmd);

	// do command line
	while (1) {
		cmd = readline("boot> ");

		if (cmd)
			exec_string(cmd);
	}

	return 0;
}
