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
// GNU readline library makes command line use easier (demonstration I/O)
#include <readline/readline.h>


struct cmd {
    char str[7];
    /** type variable indicates arguments taken.
     * 0 no argument
     * 1 string
     * 2 integer
     * 3 integer sequence
     */
    char type;
    char const *doc;
};

/** Commands.
 * Those requiring arguments are born with the extra space
 */
struct cmd cmds[] = {
    {"add ", 1, "Add payload"},
    {"save ", 1, "Save to filename"},
    {"load ", 1, "Load from filename"},
    {"prove ", 2, "Write consistency proof"},
    {"audit ", 2, "Write audit path"},
    {"list ", 3, "List leaf entries"},
    {"list", 0, "List all leaf entries"},
    {"reset", 0, "Reset to empty"},
    {"help", 0, "Get main help string"},
    {"check", 0, "Validate current tree"},
    {"", 0, NULL}		/* end */
};


int dispatch(struct blocktree_t *, char const *);
int dispatch0(struct blocktree_t *, char const *);
int dispatch1(struct blocktree_t *, char const *, char const *);
int dispatch2(struct blocktree_t *, char const *, unsigned long);
int dispatch3(struct blocktree_t *, char const *, unsigned long, unsigned long);
void print_help(FILE *);


int
main(int argc, char **argv)
{
    struct blocktree_t bt;
    char const *cmdline;

    init(&bt);

    while( (cmdline = readline(NULL)) ) {

	dispatch(&bt, cmdline);
	free((void *)cmdline);

	print_node(stdout, bt.root);
    }
    return 0;
}


int
dispatch(struct blocktree_t *bt, char const *cmdline)
{
    struct cmd const *c;
    size_t len = strlen(cmdline);
    unsigned long lo, hi;
    if(!*cmdline)
	return 1;
    for( c = cmds; *(c->str); ++c ) {
	size_t base = strlen(c->str);
	if(base <= len && !strncmp(cmdline, c->str, base)) {
	    char const *arg = cmdline+base;
	    switch(c->type) {
	    case 0:
		if(*arg)
		    fprintf(stderr, "E001 unexpected argument ignored for %s\n", c->str);
		return dispatch0(bt, c->str);
	    case 1:
		if(!*arg) {
		    fprintf(stderr, "E002 expected argument for %s\n", c->str);
		    return 1;
		}
		return dispatch1(bt, c->str, arg);
	    case 3:
		if(sscanf(arg, "%lu-%lu", &lo, &hi) == 2) {
		    if(lo > hi) {
			fputs("E003 intervals must be low to high\n", stderr);
			return 1;
		    }
		    return dispatch3(bt, c->str, lo, hi);
		}
		/* Fall through */
	    case 2:
		if(sscanf(arg, "%lu", &lo) == 1)
		    return dispatch2(bt, c->str, lo);
		break;
	    }
	    fputs("E004 cannot parse command\n", stderr);
	    return 1;
	}
    }
    fputs("E005 unknown command (use 'help' for commands)\n", stderr);
    return 1;
}


int
dispatch0(struct blocktree_t *bt, char const *cmd)
{
    // reset, help, check, list0
    switch(*cmd) {
    case 'l':
	print_tree(stdout, bt);
	break;
    case 'r':
	fputs("EXXX not implemented yet\n", stderr);
	return 1;
    case 'h':
	print_help(stdout);
	break;
    case 'c':
	fputs(validate(bt, stderr, false) ? "PASS\n" : "FAIL\n", stderr);
    }
    return 1;
}


int
dispatch1(struct blocktree_t *bt, char const *cmd, char const *payload)
{
    // add, save, load, list1
    switch(*cmd) {
    case 'a':
	grow_tree(bt, payload);
	break;
    case 's':
	save_tree(bt, payload);
	break;
    case 'l':
	if(strncmp(cmd, "load", 4) == 0) {
	    load_tree(bt, payload);
	    cksum_tree(bt);
	} else {
	    char *endptr;
	    index_t i = strtoul(payload, &endptr, 0);
	    if(i == ULONG_MAX) {
		fprintf(stdout, "E081 parse error %s\n", strerror(errno));
		return 1;
	    }
	    if(*endptr != '\0') {
		fprintf(stderr, "W082 extra characters after %lu ignored\n", i);
	    }
	    if(i >= bt->next) {
		fprintf(stdout, "E083 list out of range %lu (max is %lu)\n", i, bt->next-1);
		return 1;
	    }
	    print_node(stdout, bt->leaf_index[i]);
	}
    }
    return 1;
}


int
dispatch2(struct blocktree_t *bt, char const *cmd, unsigned long arg)
{
    // prove audit list
    switch(*cmd) {
    case 'p':
	consistency_proof(bt, arg, stdout);
	break;
    case 'a':
	audit_path(bt, arg, stdout);
	break;
    case 'l':
	break;
    }
    return 1;
}


int
dispatch3(struct blocktree_t *bt, char const *cmd, unsigned long lo, unsigned long hi)
{
    return 1;
}


void
print_help(FILE *out)
{
    struct cmd *c = cmds;
    int i = 0;
    while(*(c->str)) {
	switch(c->type) {
	case 0:
	    fprintf(out, "I%03d | %-8s           | %s\n", i++, c->str, c->doc);
	    break;
	case 1:
	    fprintf(out, "I%03d | %-8s <string>  | %s\n", i++, c->str, c->doc);
	    break;
	case 2:	    
	    fprintf(out, "I%03d | %-8s <id>      | %s\n", i++, c->str, c->doc);
	    break;
	case 3:
	    fprintf(out, "I%03d | %-8s <lo>-<hi> | %s\n", i++, c->str, c->doc);
	    fprintf(out, "I%03d | %-8s <id>      | %s\n", i++, c->str, c->doc);
	}
	++c;
    }
}
