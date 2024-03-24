#include "timber.h"

#include <string.h>
#include <stdlib.h>
// Memory requirements should not be excessive, so we 'assert' on
// mallocs (which means program will die if we run out of memory)
#include <assert.h>
#include <errno.h>
#include <sys/types.h>
// For the adler sum utility
#include <zlib.h>


struct cmd {
    char str[7];
    /** type variable indicates arguments taken.
     * 0 no argument
     * 1 string
     * 2 integer
     * 3 integer sequence
     */
    char type;
};

/** Commands.
 * Those requiring arguments are born with the extra space
 */
struct cmd cmds[] = {
    {"add ", 1},
    {"save ", 1},
    {"load ", 1},
    {"prove ", 2},
    {"audit ", 2},
    {"list ", 3},
    {"reset", 0},
    {"help", 0},
    {"quit", 0},
    {"", 0}			/* end */
};


int dispatch(char const *);
int dispatch0(char const *);
int dispatch1(char const *, char const *);
int dispatch2(char const *, unsigned long);
int dispatch3(char const *, unsigned long, unsigned long);


int
main(int argc, char **argv)
{
    struct blocktree_t bt;
    init(&bt);

    return dispatch("save foo");
}


int
dispatch(char const *cmdline)
{
    struct cmd const *c;
    size_t len = strlen(cmdline);
    unsigned long lo, hi;
    for( c = cmds; *(c->str); ++c ) {
	size_t base = strlen(c->str);
	if(base <= len && !strncmp(cmdline, c->str, base)) {
	    char const *arg = cmdline+base;
	    switch(c->type) {
	    case 0:
		if(*arg)
		    fprintf(stderr, "E001 unexpected argument ignored for %s\n", c->str);
		return dispatch0(c->str);
	    case 1:
		if(!*arg) {
		    fprintf(stderr, "E002 expected argument for %s\n", c->str);
		    return 1;
		}
		return dispatch1(c->str, arg);
	    case 3:
		if(sscanf(arg, "%lu-%lu", &lo, &hi) == 2) {
		    if(lo > hi) {
			fputs("E003 intervals must be low to high\n", stderr);
			return 1;
		    }
		    return dispatch3(c->str, lo, hi);
		}
		/* Fall through */
	    case 2:
		if(sscanf(arg, "%lu", &lo) == 1)
		    return dispatch2(c->str, lo);
		break;
	    }
	    fputs("E004 cannot parse command\n", stderr);
	    return 1;
	}
    }
    fputs("E005 unknown command\n", stderr);
    return 1;
}


int
dispatch0(char const *cmd)
{
    return 1;
}


int
dispatch1(char const *cmd, char const *payload)
{
    fprintf(stderr, "%s(%s)\n", cmd, payload);
    return 1;
}


int
dispatch2(char const *cmd, unsigned long arg)
{
    return 1;
}


int
dispatch3(char const *cmd, unsigned long lo, unsigned long hi)
{
    return 1;
}
