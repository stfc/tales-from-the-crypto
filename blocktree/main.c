#include "timber.h"

#include <string.h>
// Memory requirements should not be excessive, so we 'assert' on
// mallocs (which means program will die if we run out of memory)
#include <assert.h>
#include <errno.h>
#include <sys/types.h>
// For the adler sum utility
#include <zlib.h>


int
main(int argc, char **argv)
{
    struct blocktree_t bt;
    init(&bt);

    FILE *fp;
    int ret;

    if(argc != 2) {
	fprintf(stderr, "Usage: %s <filename>, file containing list of words to read and turn into a tree\n", argv[0]);
	return 1;
    }

    fp = fopen(argv[1], "r");
    if(!fp) {
	fprintf(stderr, "Failed to open \"%s\" for reading: %s\n", argv[1], strerror(errno));
	return 1;
    }

    ret = read_file(fp, &bt);
    fclose(fp);

    if(!ret) {
	cksum_tree(&bt);

	print_tree(stdout, &bt);
    }

    consistency_proof(&bt, 3, stdout);
    fflush(stdout);

    free_tree(&bt);
    return 0;
}
