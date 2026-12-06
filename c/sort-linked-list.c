/* header */

struct ll_node {
	void *data;
	struct ll_node *next;
};

/*
 * sorts the list in place,
 * returns the new head node
 */
struct ll_node *ll_sort(struct ll_node *head,
			int (*compare)(const void *a, const void *b));

/* impl */

#include <stddef.h>
#include <assert.h>

static struct ll_node *ll_node_merge(struct ll_node *a, struct ll_node *b,
				     int (*compare)(const void *a,
						    const void *b))
{
	struct ll_node tmp_head = { NULL, NULL };
	struct ll_node *tail = &tmp_head;

	while (a && b) {
		if (compare(a->data, b->data) <= 0) {
			tail->next = a;
			a = a->next;
		} else {
			tail->next = b;
			b = b->next;
		}
		tail = tail->next;
	}
	tail->next = a ? a : b;

	return tmp_head.next;
}

struct ll_node *ll_sort(struct ll_node *head,
			int (*compare)(const void *a, const void *b))
{
	assert(compare);

	if (!head || !head->next) {
		return head;
	}

	struct ll_node *last_left = head;
	struct ll_node *last_right = head->next;

	while (last_right && last_right->next) {
		last_left = last_left->next;
		last_right = last_right->next->next;
	}

	struct ll_node *right = last_left->next;
	last_left->next = NULL;

	struct ll_node *left_sorted = ll_sort(head, compare);
	struct ll_node *right_sorted = ll_sort(right, compare);

	return ll_node_merge(left_sorted, right_sorted, compare);
}

/* demo */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/random.h>

static int compare_ints(const void *a, const void *b)
{
	int x = *(const int *)a;
	int y = *(const int *)b;

	return (x > y) - (x < y);	/* Avoid subtraction overflow. */
}

static struct ll_node *new_random_int_node(void)
{
	struct ll_node *node = calloc(1, sizeof(struct ll_node));
	assert(node);
	node->data = calloc(1, sizeof(int));
	assert(node->data);
	unsigned int flags = 0;
	getrandom(node->data, sizeof(int), flags);
	return node;
}

int main(int argc, char **argv)
{
	int num_nodes = (argc > 1) ? atoi(argv[1]) : 0;

	if (num_nodes < 1) {
		num_nodes = 10;
	}
	struct ll_node *head = new_random_int_node();
	struct ll_node *node = head;
	for (int i = 1; i < num_nodes; ++i) {
		node->next = new_random_int_node();
		node = node->next;
	}

	printf("unsorted:\n");
	node = head;
	while (node) {
		int *int_data = node->data;
		printf("%d\n", *int_data);
		node = node->next;
	}

	head = ll_sort(head, compare_ints);

	printf("\n\nsorted:\n");
	node = head;
	while (node) {
		int *int_data = node->data;
		printf("%d\n", *int_data);
		node = node->next;
	}

	return 0;
}
