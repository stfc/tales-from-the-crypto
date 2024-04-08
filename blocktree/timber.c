/*************************************************************
 *							     *
 *	     Timber!  BlockTree example program		     *
 *		v1.1, 19 March 2024			     *
 *		v1.0, 16 October 2016			     *
 *							     *
 *	    (c) 2016-2024, UKRI-STFC (www.stfc.ac.uk)	     *
 *		 jens.jensen@stfc.ac.uk			     *
 *		   0000-0003-4714-184X			     *
 *							     *
 * This program was written to explore "blocktree" checksums,*
 * as defined in RFC 6962, but used here to checksum words   *
 * read from a file rather than certificates.  It uses an    *
 * ADLER32 checksum instead of a strong hash, but the	     *
 * checksum, of course, can be replaced with a stronger one. *
 * The program thus provides append-only logging with the    *
 * peers keeping the server honest.			     *
 *							     *
 * v1.1 is extended to continue running to provide (or at    *
 * least demonstrate) irreversible log functionality	     *
 * including the audit/proofs				     *
 *************************************************************/

// This implementation requires the getline() GNU extension,
// and zlib for the implementation of the ADLER32 checksum.
//
// How to build:
// gcc -Wall -o timber timber.c -lz
//
// How to run (in a terminal):
// ./timber
// It will then listen on stdin and provide output to stdout
// (and errors to stderr).  Type CTRL-d (EOF) to exit.
// Type help to get help.



#include "timber.h"

#include <string.h>
// Memory requirements should not be excessive, so we 'assert' on
// mallocs (which means program will die if we run out of memory)
#include <assert.h>
#include <errno.h>
#include <sys/types.h>
// For the adler sum utility
#include <zlib.h>




void
init(struct blocktree_t *b)
{
    // The root node needs to be allocated, because free_tree() will free it!
    b->root = alloc_node();
    b->alloc = 256;
    b->leaf_index = (struct node_t **)malloc(b->alloc * sizeof(struct node_t *));
    b->next = 0;
}


struct node_t const *
lookup(struct blocktree_t const *b, index_t k)
{
    if(k < b->next)
	return b->leaf_index[k];
    return NULL;
}


index_t
rlookup(struct blocktree_t const *b, struct node_t const *n)
{
    index_t i;
    for(i = 0; i < b->next; ++i)
	if(n == b->leaf_index[i])
	    return i;
    // cannot happen
    fputs("reverse lookup of non-leaf node\n", stderr);
    assert(false);
};


void
add_to_index(struct blocktree_t *tree, struct node_t *node)
{
    if(tree->next == tree->alloc) {
	tree->alloc <<= 1;
	tree->leaf_index = (struct node_t **)realloc(tree->leaf_index, tree->alloc * sizeof(struct node_t *));
	assert(tree->leaf_index);
    }
    tree->leaf_index[tree->next++] = node;
}


void
dump_leaves(struct blocktree_t *tree, FILE *dump)
{
    index_t k;
    struct node_t **node = tree->leaf_index;
    for(k = 0; k < tree->next; ++k) {
	fprintf(dump, "%08lu\t%08x\t", k, (*node)->cksum);
	for(int y = 0; y < (*node)->elength; ++y)
	    fprintf(dump, "%c", ((*node)->entry)[y]);
	fputs("\n", dump);
	++node;
    }
}


struct node_t *
alloc_node()
{
    // Allocating a node creates an empty tree by default
    struct node_t *p = (struct node_t *)malloc(sizeof(struct node_t));
    assert(p);
    p->left = NULL;
    p->right = NULL;
    p->parent = NULL;
    p->base = p->elength = '\0';
    p->entry[0] = '\0';
    p->cksum = 0;
    return p;
}


void
checksum(char const *q, size_t len, u_int32_t *buf)
{
    // Calling the zlib functions for the implementation of the ADLER32 checksum
    uLong cksum = adler32(0, Z_NULL, 0);
    if(len > 0) {
	cksum = adler32(cksum, (const Bytef *)q, len);
    }
    *buf = (u_int32_t)cksum;
}


int
node_is_leaf(struct node_t const *p)
{
    // Unless the tree is empty, a node is a leaf node iff it does not
    // have a left subtree
    return p->left == NULL;
}


int
setword_node(struct blocktree_t *tree, struct node_t *p, char const *str)
{
    size_t n = strlen(str);
    if(n > 14) {
	fprintf(stderr, "Word \"%s\" too long\n", str);
	return -1;
    }
    memcpy(p->entry, str, n);
    p->base = '\0';
    p->elength = n;
    // Allocate a new index record
    add_to_index(tree, p);
    return 0;
}


int
getword_node(struct node_t const *p, char *buf)
{
    if(!node_is_leaf(p))
	return -1;
    memcpy(buf, p->entry, p->elength);
    buf[(int)(p->elength)] = '\0';
    return 0;
}


void
free_node(struct node_t *p)
{
    free(p);
    p = NULL;
}


void
free_tree1(struct node_t *p)
{
    if(p->left) {
	free_tree1(p->left);
	p->left = NULL;
    }
    if(p->right) {
	free_tree1(p->right);
	p->right = NULL;
    }
    free_node(p);
}


void
free_tree(struct blocktree_t *bt)
{
    free_tree1(bt->root);
    free(bt->leaf_index);
    bt->leaf_index = NULL;
}


void
cksum_tree1(struct node_t *p) {
    if(node_is_leaf(p)) {
	// Note that the base byte is summed as well - should be NUL for a leaf
	checksum(&(p->base), p->elength+1, &(p->cksum));
    }
    else {
	int len = 1;	    /* number of bytes to checksum */
	// The left subtree must always be defined
	cksum_tree1(p->left);
	if(p->right) cksum_tree1(p->right);
	// set the base to value 1
	p->base = '\001';
	// copy the left checksum into the word
	memcpy(&(p->entry[0]), &(p->left->cksum), sizeof(u_int32_t));
	len += sizeof(u_int32_t);
	if(p->right) {
	    memcpy(&(p->entry[sizeof(u_int32_t)]), &(p->right->cksum), sizeof(u_int32_t));
	    len += sizeof(u_int32_t);
	}
	// ... and now checksum the node
	checksum(&(p->base), len, &(p->cksum));
    }
}


void
cksum_tree(struct blocktree_t *bt)
{
    cksum_tree1(bt->root);
}


// Helper function for make_tree: find largest power of two strictly smaller than a given (positive) number
index_t
make_tree_cut(index_t k)
{
    assert(k);
    if(k == 1) return 0;
    index_t m = 1;
    for(;;) {
	index_t m1 = m << 1;
	assert(m1);		/* check that we haven't overflowed */
	if(m1 >= k)
	    return m;
	m = m1;
    }
}


// Build a tree in 'tree' from array entries up from 'lower' up to but not including 'upper'
void
make_tree_sub(struct blocktree_t *tree, struct array_t const *a, struct node_t *node, index_t lower, index_t upper)
{
    index_t cut;
    assert(upper > lower);
    if(upper - lower == 1) {
	// Leaf node
	setword_node(tree, node, get_array_entry(a, lower));
	return;
    }
    cut = lower + make_tree_cut(upper-lower);
    node->left = alloc_node();
    node->left->parent = node;
    make_tree_sub(tree, a, node->left, lower, cut);
    if(cut < upper) {
	node->right = alloc_node();
	node->right->parent = node;
	make_tree_sub(tree, a, node->right, cut, upper);
    }
}


void
make_tree(struct array_t const *a, struct blocktree_t *tree)
{
    index_t cut;
    switch(get_array_size(a)) {
    case 0:
	return;
    case 1:
	setword_node(tree, tree->root, get_array_entry(a, 0));
	return;
    }
    // Array size is >= 2
    cut = make_tree_cut(get_array_size(a));
    // Left subtree
    tree->root->left = alloc_node();
    tree->root->left->parent = tree->root;
    make_tree_sub(tree, a, tree->root->left, 0, cut);
    if(cut < get_array_size(a)) {
	tree->root->right = alloc_node();
	tree->root->right->parent = tree->root;
	make_tree_sub(tree, a, tree->root->right, cut, get_array_size(a));
    }
}


void
grow_tree(struct blocktree_t *tree, char const *payload)
{
    struct node_t *new = alloc_node();
    /* Find a place to hook into the tree */
    struct node_t *p = tree->leaf_index[tree->next-1];

}


void
print_node(FILE *stream, struct node_t const *p)
{
    if(!p) {
	fputs("A001 NULL\n", stream);
	return;
    }
    if(node_is_leaf(p)) {
	char s[16];
	getword_node(p, s);
	fprintf(stream, "%08X - %s\n", (unsigned int)p->cksum, s);
    } else {
	fprintf(stream, "%08X\n", (unsigned int)p->cksum);
    }
}


void
print_tree1(FILE *stream, struct node_t const *p, int lvl)
{
    int i;
    // Indentation
    assert(sizeof(u_int32_t) == sizeof(unsigned int));
    for(i = 0; i < lvl; ++i) fprintf(stream, "	");
    print_node(stream, p);
    if(!node_is_leaf(p)) {
	print_tree1(stream, p->left, lvl+1);
	print_tree1(stream, p->right, lvl+1);
    }
}


void
print_tree(FILE *stream, struct blocktree_t const *b)
{
    print_tree1(stream, b->root, 0);
}


struct node_t const *
earliest_leaf(struct node_t const *node)
{
    return node_is_leaf(node) ? node : earliest_leaf(node->left);
}


struct node_t const *
latest_leaf(struct node_t const *node)
{
    if(node_is_leaf(node))
	return node;
    // Right subtree might be null in which case the leaf will be in the left
    return latest_leaf(node->right ? node->right : node->left);
}


struct node_t const *
lookup_proof_sub(struct blocktree_t const *tree, struct node_t const *node, index_t lo, index_t hi, index_t cut)
{
    index_t mlo = rlookup(tree, earliest_leaf(node)),
	mhi = rlookup(tree, latest_leaf(node))+1;

    /* Shortcut */
    if(hi-lo == 1)
	return tree->leaf_index[lo];

    /* There is a better way of doing this but at least it's only O(log2(n))^2 or something */
    if(lo == mlo && hi == mhi)
	return node;

    /* Since we start from the top, we can only narrow but there is at most one proof,
       so we have to narrow carefully.  Also this is a bit different from the description of the
       RFC though it ends up with the same result - probably */
    if( lo < mlo || hi > mhi || cut == 1 )
	return NULL;

    /* It's in the left subtree or in the right, or it doesn't exist */
    if(hi <= cut && node->left)
	return lookup_proof_sub(tree, node->left, lo, hi, cut >> 1);
    if(lo >= cut && node->right)
	return lookup_proof_sub(tree, node->right, lo, hi, cut >> 1);
    return NULL;
}
   

/* See if we can find a single proof encompassing leaves up from lo to below hi
 * It has to be a single node to be a concise proof */
struct node_t const *
lookup_proof(struct blocktree_t const *tree, index_t lo, index_t hi)
{
    return lookup_proof_sub(tree, tree->root, lo, hi, make_tree_cut(tree->next));
}
   

void
subproof(struct blocktree_t const *tree, struct node_t const *subtree, index_t m, index_t lo, index_t hi, bool b, FILE *fp)
{
    if(m == hi) {
	if(b)
	    print_node(fp, subtree);
	return;
    }

    index_t k = make_tree_cut(hi-lo)+lo;
    if(m <= k) {
	subproof(tree, subtree, m, lo, k, b, fp);
	fprintf(fp, "%lu-%lu ", k, hi);
	print_node(fp, lookup_proof(tree, k, hi));
    } else {
	subproof(tree, subtree, m, k, hi, false, fp);
	fprintf(fp, "%lu-%lu ", lo, k);
	print_node(fp, lookup_proof(tree, lo, k));
    }
}


void
consistency_proof(struct blocktree_t const *tree, index_t m, FILE *fp)
{
    if(m > tree->next) {
	fputs("E001 no proof for future entries\n", stderr);
	return;
    }
    fputs("-----BEGIN PROOF-----\n", fp);
    subproof(tree, tree->root, m, 0, tree->next, true, fp);
    fputs("-----END PROOF-----\n", fp);
}


void
audit_path(struct blocktree_t *, index_t, FILE *)
{
    fputs("audit path not implemented yet\n", stderr);
}


void
validate_sub(struct node_t const *current, struct blocktree_t const *tree,
	     index_t *node, index_t *leaf, FILE *err, bool debug, bool *retval)
{
    struct node_t const *left = current->left, *right = current->right;
    if(left) {
	// Left node's parent should be current node
	if(left->parent != current) {
	    fprintf(err, "Node %0lu left parent link wrong\n", *node);
	    *retval = false;
	}
	++*node;
	validate_sub(left, tree, node, leaf, err, debug, retval);
	if(right) {
	    if(right->parent != current) {
		fprintf(err, "Node %0lu left parent link wrong\n", *node);
		*retval = false;
	    }
	    ++*node;
	    validate_sub(right, tree, node, leaf, err, debug, retval);
	}
	return;
    }
    if(right) {
	fprintf(err, "Node %lu has NULL left but non-NULL right subtree\n", *node);
	*retval = false;
	if(right->parent != current)
	    fprintf(err, "Node %lu right subtree moreover has incorrect parent\n", *node);
	return;
    }
    // Here, left and right are both NULL, i.e. this is a leaf node
    if(tree->leaf_index[*leaf] != current) {
	fprintf(err, "Node %lu leaf mismatch\n", *node);
	*retval = false;
    }
    ++*leaf;
}


bool
validate(struct blocktree_t const *tree, FILE *err, bool debug)
{
    bool retval = true;
    // Node global count
    index_t node = 0;
    index_t leaf = 0;
    validate_sub(tree->root, tree, &node, &leaf, err, debug, &retval);
    if(leaf != tree->next) {
	fprintf(err, "Expected %lu leaves, counted %lu\n", tree->next, leaf);
	return false;
    }
    return retval;
}


void
init_array(struct array_t *a)
{
    a->stuff = (char const **)malloc(1024 * sizeof(char const *));
    assert(a->stuff);
    a->allocsize = 256;
    a->usedsize = 0;
}


void
free_array(struct array_t *a)
{
    int i;
    for(i = 0; i < a->usedsize; ++i) {
	free((void *)((a->stuff)[i]));
	(a->stuff)[i] = NULL;
    }
    free((void *)a->stuff);
    a->stuff = NULL;
    a->allocsize = 0;
    a->usedsize = 0;
}


size_t
get_array_size(struct array_t const *a)
{
    return a->usedsize;
}


void
pushback_array(struct array_t *a, char const *s)
{
    if(a->usedsize == a->allocsize) {
	char const **f = (char const **)realloc(a->stuff, 2 * a->allocsize * sizeof(char const *));
	assert(f);
	a->stuff = f;
	// Double the size allocated for the array
	a->allocsize <<= 1;
    }
    (a->stuff)[a->usedsize] = s;
    ++(a->usedsize);
}


// get entry at index
char const *
get_array_entry(struct array_t const *a, size_t k)
{
    if(k >= a->usedsize) {
	fprintf(stderr, "Array index out of bounds - %u/%u\n", (unsigned int)k, (unsigned int)a->usedsize);
	return NULL;
    }
    return (a->stuff)[k];
}


void
load_tree(struct blocktree_t *tree, char const *filename)
{
    if(strchr(filename, '/'))
	fputs("E013 slashes not allowed in file paths for security reasons\n", stdout);
    FILE *fp = fopen(filename, "r");
    if(!fp) {
	fprintf(stderr, "E014 file error: %s\n", strerror(errno));
	return;
    }
    if(read_file(fp, tree))
	fputs("E015 read error\n", stdout);
}


void
save_tree(struct blocktree_t const *tree, char const *filename)
{
    unsigned long i;
    if(strchr(filename, '/'))
	fputs("E016 slashes not allowed in file paths for security reasons\n", stdout);
    FILE *fp = fopen(filename, "w");
    if(!fp) {
	fprintf(stderr, "E017 file error: %s\n", strerror(errno));
	return;
    }
    for(i = 0; i < tree->next; ++i) {
	struct node_t const *current = tree->leaf_index[i];
	char buf[16];
	memcpy(buf, current->entry, current->elength);
	buf[(unsigned int)current->elength] = '\0';
	// For now we just print the payload string
	fprintf(fp, "%s\n", buf);
    }
    fclose(fp);
}


int
read_file(FILE *fp, struct blocktree_t *b)
{
    struct array_t a;
    int ret;

    init_array(&a);

    ret = read_file_to_array(fp, &a);

    // If make_tree returned a boolean
    // return ret || make_tree(&a, b);
    if(!ret)
	make_tree(&a, b);
    free_array(&a);
    return ret;
}



int
read_file_to_array(FILE *fp, struct array_t *a)
{
    unsigned int lineno = 0;
    size_t bufsize = 80;
    char *buf = (char *)malloc(bufsize);
    assert(buf);

    errno = 0;
    for(;;) {
	ssize_t len = getline(&buf, &bufsize, fp);
	++lineno;
	if(len < 0) {
	    if(errno != 0) {
		fprintf(stderr, "Read error at line %u: %s\n", lineno, strerror(errno));
		return -1;
	    }
	    return 0;
	}
	else if(len > 0) {
	    // Chomp the string
	    if(buf[len-1] == '\n') --len;
	    char *d = (char *)malloc(len+1);
	    assert(d);
	    d[len] = '\0';
	    memcpy(d, buf, len);
	    pushback_array(a, d);
	}
	else			/* len is zero */
	    break;
    }
    return 0;
}
