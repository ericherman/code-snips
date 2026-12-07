/* header */

struct ll_node {
	void *data;
	struct ll_node *next;
};

/*
 * sorts the list in place,
 * returns the new head node
 *
 * this is a stable sort (equal nodes preserve their original order)
 * time complexity: O(n log n)
 * space complexity: O(log n) (no allocation, but recursion uses stack)
 */
struct ll_node *ll_top_down_merge_sort(struct ll_node *head,
				       int (*compare)(const void *a,
						      const void *b));

/*
 * sorts the list in place,
 * returns the new head node
 *
 * this is a stable sort (equal nodes preserve their original order)
 * time complexity: O(n log n)
 * space complexity: O(1) (no allocation, no stack)
 */
struct ll_node *ll_bottom_up_merge_sort(struct ll_node *head,
					int (*compare)(const void *a,
						       const void *b));

/* impl */

#include <stddef.h>
#include <assert.h>

/*
 * returns the head node of the merged list,
 * optionally, will provide the pointer to the tail node if the
 * out_tail parameter is non-NULL
 */
static struct ll_node *ll_merge_sorted_tails(struct ll_node *a,
					     struct ll_node *a_tail,
					     struct ll_node *b,
					     struct ll_node *b_tail,
					     int (*compare)(const void *a,
							    const void *b),
					     struct ll_node **out_tail)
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

	if (a) {
		tail->next = a;
		tail = a_tail;
	} else if (b) {
		tail->next = b;
		tail = b_tail;
	}

	if (out_tail) {
		*out_tail = tail == &tmp_head ? NULL : tail;
	}

	return tmp_head.next;
}

/*
 * returns the head node of the merged list
 */
static struct ll_node *ll_merge_sorted(struct ll_node *a,
				       struct ll_node *b,
				       int (*compare)(const void *a,
						      const void *b))
{
	return ll_merge_sorted_tails(a, NULL, b, NULL, compare, NULL);
}

/*
 * a "divide and conquer" sort, recursively splits the list in half,
 * and sorts each half and merges the sorted sublists
 */
struct ll_node *ll_top_down_merge_sort(struct ll_node *head,
				       int (*compare)(const void *a,
						      const void *b))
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

	struct ll_node *left_sorted = ll_top_down_merge_sort(head, compare);
	struct ll_node *right_sorted = ll_top_down_merge_sort(right, compare);

	return ll_merge_sorted(left_sorted, right_sorted, compare);
}

/*
 * starts with runs of length 1 and repeatedly merge adjacent pairs of runs,
 * doubling the run length each pass
 *
 * each run, it "walks and cuts", which is why the loop has three nested levels
 * (pass over widths, walk to the right run, merge)
 */
struct ll_node *ll_bottom_up_merge_sort(struct ll_node *head,
					int (*compare)(const void *a,
						       const void *b))
{
	assert(compare);

	if (!head || !head->next) {
		return head;
	}

	struct ll_node *node;

	size_t n = 0;
	for (node = head; node; node = node->next) {
		++n;
	}

	struct ll_node tmp_head;
	struct ll_node *tail;

	size_t width = 1;
	while (width < n) {
		tmp_head.next = NULL;
		tail = &tmp_head;
		node = head;

		while (node) {
			struct ll_node *left = node;
			struct ll_node *right = node;
			size_t left_len = 0;
			size_t right_len = 0;

			/* advance right to the start of the right run
			 * and cut the left run off from the right run */
			struct ll_node *last_left = NULL;
			while (right && left_len < width) {
				last_left = right;
				right = right->next;
				++left_len;
			}
			if (last_left) {
				last_left->next = NULL;
			}

			/* measure and isolate the right run */
			struct ll_node *last_right = NULL;
			struct ll_node *next_run = right;

			while (next_run && right_len < width) {
				last_right = next_run;
				next_run = next_run->next;
				++right_len;
			}

			if (last_right) {
				last_right->next = NULL;
			}

			struct ll_node *merged_tail;
			struct ll_node *merged =
			    ll_merge_sorted_tails(left, last_left, right,
						  last_right, compare,
						  &merged_tail);

			tail->next = merged;
			tail = merged_tail;
			tail->next = NULL;

			node = next_run;
		}

		head = tmp_head.next;

		width = width > n / 2 ? n : 2 * width;
	}

	return head;
}

/* demo */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/random.h>

static int compare_ints(const void *a, const void *b)
{
	int x = *(const int *)a;
	int y = *(const int *)b;

	return (x > y) - (x < y);	/* Avoid subtraction overflow. */
}

static struct ll_node *new_int_node(int *vals, size_t pos)
{
	struct ll_node *node = calloc(1, sizeof(struct ll_node));
	assert(node);

	node->data = calloc(1, sizeof(int));
	assert(node->data);

	memcpy(node->data, vals + pos, sizeof(int));

	return node;
}

static void demo_sort(int *vals, size_t num_nodes, const char *sort_name,
		      struct ll_node *(*ll_sort) (struct ll_node *head,
						  int (*compare) (const void *a,
								  const void *b)
		      ), int print_unsorted)
{
	struct ll_node *head = new_int_node(vals, 0);
	struct ll_node *node = head;
	for (size_t i = 1; i < num_nodes; ++i) {
		node->next = new_int_node(vals, i);
		node = node->next;
	}

	if (print_unsorted) {
		printf("unsorted:\n");
		node = head;
		while (node) {
			int *int_data = node->data;
			printf("%21d\n", *int_data);
			node = node->next;
		}
	}

	head = ll_sort(head, compare_ints);

	printf("\n%s:\n", sort_name);
	node = head;
	while (node) {
		int *int_data = node->data;
		printf("%21d\n", *int_data);
		node = node->next;
	}

	node = head;
	while (node) {
		struct ll_node *to_free = node;
		node = node->next;
		free(to_free);
	}
}

int main(int argc, char **argv)
{
	int n = (argc > 1) ? atoi(argv[1]) : 0;
	if (n < 1) {
		n = 10;
	}
	size_t num_nodes = (size_t)n;

	int *vals = calloc(num_nodes, sizeof(int));
	assert(vals);

	unsigned int flags = 0;
	getrandom(vals, num_nodes * sizeof(int), flags);

	demo_sort(vals, num_nodes, "ll_top_down_merge_sort",
		  ll_top_down_merge_sort, 1);

	demo_sort(vals, num_nodes, "ll_bottom_up_merge_sort",
		  ll_bottom_up_merge_sort, 0);

	free(vals);

	return 0;
}
