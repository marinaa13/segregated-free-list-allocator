#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <math.h>

#define MAX_STRING_SIZE 601

#define DIE(assertion, call_description)				\
	do {								\
		if (assertion) {					\
			fprintf(stderr, "(%s, %d): ",			\
					__FILE__, __LINE__);		\
			perror(call_description);			\
			exit(errno);				        \
		}							\
	} while (0)

// Standard struct for the list's node
typedef struct dll_node_t dll_node_t;
struct dll_node_t {
	void *data; // Used void* to store any type of data
	dll_node_t *prev, *next;
};

// Standard struct for the list
typedef struct doubly_linked_list_t doubly_linked_list_t;
struct doubly_linked_list_t {
	dll_node_t *head;
	unsigned int data_size;
	unsigned int size;
};

// Struct for the block's information, stored in node->data
typedef struct info_t info_t;
struct info_t {
	int address;
	void *data;
	int data_size;
};

// Function to create and allocate memory for the list
doubly_linked_list_t*
dll_create(unsigned int data_size)
{
	doubly_linked_list_t *list = malloc(sizeof(doubly_linked_list_t));
	DIE(!list, "Error: malloc failed\n");
	list->size = 0;
	list->head = NULL;
	list->data_size = data_size;
	return list;
}

/* The function returns a pointer to the node at position n in the list.
 * The positions in the list are indexed starting with 0. If n >= nr_nodes,
 * then the last node is returned. */
dll_node_t*
dll_get_nth_node(doubly_linked_list_t *list, unsigned int n)
{
	dll_node_t *aux = list->head;
	if (n >= list->size)
		n = n % list->size;
	if (list->size == 0)
		return NULL;
	for (unsigned int i = 0; i < n; i++)
		aux = aux->next;
	return aux;
}

/* Based on the data sent through the new_data pointer, a new node is created
 * which is added to position n of the list represented by the list pointer.
 * If n >= nr_nodes, then I add the new node to the end of the list. */
void
dll_add_nth_node(doubly_linked_list_t *list, unsigned int n,
				 const void *new_data)
{
	dll_node_t *new_node = malloc(sizeof(dll_node_t));
	DIE(!new_node, "Error: malloc failed\n");
	if (n >= list->size)
		n = list->size;
	if (list->size == 0) {
		new_node->next = NULL;
		new_node->prev = NULL;
		new_node->data = malloc(list->data_size);
		DIE(!new_node->data, "Error: malloc failed\n");
		memcpy(new_node->data, new_data, list->data_size);
		list->head = new_node;
	} else if (n == 0) {
		new_node->next = list->head;
		list->head->prev = new_node;
		new_node->prev = NULL;
		new_node->data = malloc(list->data_size);
		DIE(!new_node->data, "Error: malloc failed\n");
		memcpy(new_node->data, new_data, list->data_size);
		list->head = new_node;
	} else {
		dll_node_t *current_node = dll_get_nth_node(list, n - 1);
		new_node->next = current_node->next;
		new_node->prev = current_node;
		new_node->data = malloc(list->data_size);
		DIE(!new_node->data, "Error: malloc failed\n");
		memcpy(new_node->data, new_data, list->data_size);
		current_node->next = new_node;
		if (n != list->size) {
			current_node = new_node->next;
			current_node->prev = new_node;
		}
	}
	list->size++;
}

/* Remove the node at position n from the list whose pointer is sent as
 * parameter. The function returns a pointer to this node. If
 * n >= nr_nodes - 1, the node is removed from the end of list. */
dll_node_t*
dll_remove_nth_node(doubly_linked_list_t *list, unsigned int n)
{
	if (n > list->size - 1)
		n = list->size - 1;
	if (list->size == 0)
		return NULL;
	if (n == 0) {		// se schimba head-ul
		dll_node_t *removed = list->head;
		list->size--;
		if (list->size == 0) {
			list->head = NULL;
			return removed;
		}
		list->head = list->head->next;
		list->head->prev = NULL;
		return removed;
	}
	dll_node_t *removed = dll_get_nth_node(list, n);
	dll_node_t *before_removed = dll_get_nth_node(list, n - 1);
	list->size--;
	if (n == list->size) {
		before_removed->next = NULL;
		return removed;
	}
	before_removed->next = removed->next;
	removed->next->prev = removed->prev;
	return removed;
}

// The function returns the number of nodes in the list
unsigned int
dll_get_size(doubly_linked_list_t *list)
{
	return list->size;
}

/* The function frees the memory used by all the nodes in the list, and lastly
 * frees the memory used by the list structure. */
void
dll_free(doubly_linked_list_t **pp_list)
{
	dll_node_t *aux = (*pp_list)->head;
	for (unsigned int i = 0; i < (*pp_list)->size; i++) {
		dll_node_t *cur = aux;
		info_t *info = (info_t *)cur->data;
		aux = aux->next;
		free(info->data);
		free(cur->data);
		free(cur);
	}
	free(*(pp_list));
}

// Struct to store all the information about the segregated free list
typedef struct list_t list_t;
struct list_t {
	doubly_linked_list_t **free_list;
	int start_address;
	int num_of_lists, num_of_bytes;
	int total_mem, allocd_mem, free_blocks, allocd_blocks;
	int malloc_calls, free_calls, num_of_fragmentations;
	int type;
};

// Function to create the segregated free list, with all of its information
list_t *create(void)
{
	list_t *sfl = malloc(sizeof(list_t));
	DIE(!sfl, "Error: malloc failed\n");
	char buffer;
	scanf("%c", &buffer);
	scanf("%X", &sfl->start_address);	// the list's start address
	scanf("%d", &sfl->num_of_lists);	// the number of lists
	scanf("%d", &sfl->num_of_bytes);	// the number of bytes / list
	scanf("%d", &sfl->type);			// the reconstruction type
	//Allocate memory for the array of lists
	sfl->free_list = malloc(sfl->num_of_lists * sizeof(doubly_linked_list_t));
	DIE(!sfl->free_list, "Error: malloc failed\n");
	sfl->free_blocks = 0;
	int current_address = sfl->start_address;
	for (int i = 0; i < sfl->num_of_lists; i++) {
		sfl->free_list[i] = dll_create(sizeof(info_t));
		doubly_linked_list_t *list = sfl->free_list[i];
		// The size of every block in the current list
		int curr_block_size = pow(2, i + 3);
		// The number of blocks in the current list
		int curr_num_of_blocks = sfl->num_of_bytes / curr_block_size;
		sfl->free_blocks += curr_num_of_blocks;	// Total number of free blocks
		// Adding the free blocks in the list
		for (int j = 0; j < curr_num_of_blocks; j++) {
			info_t *new = malloc(sizeof(info_t));
			DIE(!new, "Error: malloc failed\n");
			new->data = NULL;
			new->address = current_address;
			new->data_size = curr_block_size;
			dll_add_nth_node(list, j, new);
			current_address += curr_block_size;
			free(new);
		}
	}
	// Initializing all the members of the struct
	sfl->malloc_calls = 0;
	sfl->free_calls = 0;
	sfl->total_mem = sfl->num_of_bytes * sfl->num_of_lists;
	sfl->allocd_mem = 0;
	sfl->allocd_blocks = 0;
	sfl->num_of_fragmentations = 0;
	return sfl;
}

// Function to create a new free list and add it to position poz of the array
void add_new_free_list(list_t *sfl, int poz)
{
	sfl->num_of_lists++;
	sfl->free_list = realloc(sfl->free_list, sfl->num_of_lists *
							 sizeof(doubly_linked_list_t));
	DIE(!sfl->free_list, "Error: realloc failed\n");

	for (int i = sfl->num_of_lists - 1; i > poz; i--)
		sfl->free_list[i] = sfl->free_list[i - 1];

	sfl->free_list[poz] = dll_create(sizeof(info_t));
}

// Function to remove the free list from the position poz of the array
void remove_free_list(list_t *sfl, int poz)
{
	sfl->num_of_lists--;
	if (sfl->num_of_lists != 0) {
		sfl->free_list = realloc(sfl->free_list, sfl->num_of_lists *
								 sizeof(doubly_linked_list_t));
		DIE(!sfl->free_list, "Error: realloc failed\n");
		dll_free(&sfl->free_list[poz]);
		for (int i = poz; i < sfl->num_of_lists; i++)
			sfl->free_list[i] = sfl->free_list[i + 1];
	} else {
		dll_free(&sfl->free_list[poz]);
		sfl->free_list = realloc(sfl->free_list, sfl->num_of_lists *
								 sizeof(doubly_linked_list_t));
	}
}

// Function to add a new block to the list of allocated blocks
void add_to_sal(doubly_linked_list_t *sal, info_t *new,
				int removed_address)
{
	if (sal->size == 0) {
		dll_add_nth_node(sal, 0, new);
	} else {
		unsigned int i;
		dll_node_t *aux = sal->head;
		for (i = 0; i < sal->size; i++) {
			info_t *sal_data = (info_t *)aux->data;
			if (removed_address > sal_data->address) {
				aux = aux->next;
			} else {
				dll_add_nth_node(sal, i, new);
				break;
			}
		}
		if (i == sal->size) {	//am ajuns la final
			dll_add_nth_node(sal, i, new);
		}
	}
}

// Function to add a new block to the free list
void add_to_sfl(list_t **s, info_t *new2, int *ok, int i)
{
	list_t *sfl = (*s);
	if (sfl->num_of_lists == 0) {
		add_new_free_list(sfl, 0);
		dll_add_nth_node(sfl->free_list[0], 0,  new2);
		(*ok) = 1;
	} else {
		for (int j  = 0; j <= i && (*ok) == 0; j++) {
			info_t *sfl_data = (info_t *)sfl->free_list[j]->head->data;
			if (new2->data_size == sfl_data->data_size) {
		// Based on the address, searching for the right spot to add the block
				unsigned int k;
				dll_node_t *aux = sfl->free_list[j]->head;
				for (k = 0; k < sfl->free_list[j]->size; k++) {
					info_t *info = (info_t *)aux->data;
					if (new2->address > info->address) {
						aux = aux->next;
					} else {
						dll_add_nth_node(sfl->free_list[j], k, new2);
						break;
					}
				}
				if (k == sfl->free_list[j]->size) {	// reached the end
					dll_add_nth_node(sfl->free_list[j], k, new2);
				}
				(*ok) = 1;
			} else if (new2->data_size < sfl_data->data_size) {
				// need to add a new list to sfl
				add_new_free_list(sfl, j);
				dll_add_nth_node(sfl->free_list[j], 0,  new2);
				(*ok) = 1;
			}
		}
	}
}

// Function to allocated memory of a specified number of bytes
void malloc_func(list_t *sfl, doubly_linked_list_t *sal)
{
	char buffer;
	scanf("%c", &buffer);
	int num;
	scanf("%d", &num);
	int ok = 0;

	for (int i = 0; i < sfl->num_of_lists && ok == 0; i++) {
		doubly_linked_list_t *list = sfl->free_list[i];
		info_t *sfl_data = (info_t *)list->head->data;
		if (num == sfl_data->data_size) {
			sfl->free_blocks--;
			dll_node_t *removed = dll_remove_nth_node(list, 0);
			info_t *removed_data = (info_t *)removed->data;
			// address to be added
			int removed_address = removed_data->address;

			info_t *new = malloc(sizeof(info_t));
			DIE(!new, "Error: malloc failed\n");
			new->data_size = num;
			new->address = removed_address;
			new->data = calloc(new->data_size, sizeof(char));
			DIE(!new->data, "Error: calloc failed\n");
			add_to_sal(sal, new, removed_address);

			if (list->size == 0)
				remove_free_list(sfl, i);
			free(removed->data);
			free(removed);
			free(new);
			ok = 1;
		} else if (num < sfl_data->data_size) { // need to fragmentate
			sfl->num_of_fragmentations++;
			int initial_block_size = sfl_data->data_size;
			dll_node_t *removed = dll_remove_nth_node(list, 0);
			info_t *removed_data = (info_t *)removed->data;
			int removed_address = removed_data->address;

			info_t *new = malloc(sizeof(info_t));
			DIE(!new, "Error: malloc failed\n");
			new->address = removed_address;
			new->data_size = num;
			new->data = calloc(new->data_size, sizeof(char));
			DIE(!new->data, "Error: calloc failed\n");
			add_to_sal(sal, new, removed_address);

			if (list->size == 0)
				remove_free_list(sfl, i);
			free(new);
			info_t *new2 = malloc(sizeof(info_t));	//block to be added
			DIE(!new2, "Error: malloc failed\n");
			new2->address = removed_address + num;
			// the remaining number of bytes that need to be added in sfl
			new2->data_size = initial_block_size - num;
			new2->data = NULL;
			add_to_sfl(&sfl, new2, &ok, i);
			free(removed->data);
			free(removed);
			free(new2);
		}
	}
	if (ok == 0) {
		printf("Out of memory\n");
	} else {
		sfl->allocd_blocks++;
		sfl->allocd_mem += num;
		sfl->malloc_calls++;
	}
}

// Function to free the program's memory (both sfl and sal lists)
void destroy_heap(list_t *sfl, doubly_linked_list_t *sal)
{
	for (int i = 0; i < sfl->num_of_lists; i++)
		dll_free(&sfl->free_list[i]);
	free(sfl->free_list);
	free(sfl);
	dll_free(&sal);
}

/* Function that returns 1 if starting with the address stored in node->data,
 * there are enough contiguous blocks of memory to write a string of
 * num_of_bytes length and 0 otherwise. */
int check_contiguous(doubly_linked_list_t *sal, int num_of_bytes,
					 dll_node_t *node)
{
	int curr_num_of_bytes = 0, address;
	info_t *info = (info_t *)node->data;
	address = info->address;		// The starting address
	do {
		info_t *info = (info_t *)node->data;
		// Checking if the current block follows the previous one
		if (address != info->address)
			break;
		// The address where the following block is supposed to be
		address += info->data_size;
		// The current number of bytes that are contiguous
		curr_num_of_bytes += info->data_size;
		node = node->next;
	} while (curr_num_of_bytes < num_of_bytes && node);
	if (curr_num_of_bytes >= num_of_bytes)
		return 1;
	return 0;
}

/* Function used for the WRITE command; it separates the text to be written
 * (stored in the parameter s after the execution) from the number of bytes at
 * the end of the line, which the function returns. It also eliminates the
 * " characters from the beggining and the end of the string */
int get_text(char s[])
{
	char number[5];
	int size = 0;
	for (unsigned int i = strlen(s) - 1; s[i] != ' '; i--)
		number[size++]  = s[i];
	number[size] = '\0';
	for (int i = 0, j = strlen(number) - 1; i <= j; i++, j--) {
		char c = number[i];
		number[i] = number[j];
		number[j] = c;
	}
	int n;
	n = atoi(number);	// the number of bytes to be written
	// Eliminating the " characters from the beggining and the end
	s[strlen(s) - 1 - strlen(number) - 1] = '\0';
	char aux[strlen(s)];
	strcpy(aux, s + 1);
	strcpy(s, aux);
	return n;
}

/* Function to write the string text in the necessary number of blocks,
 * starting with the one stored in node */
void write_in_block(doubly_linked_list_t *sal, char text[], dll_node_t *node)
{
	int length = strlen(text);
	while (length > 0) {
		info_t *info = (info_t *)node->data;
		int block_length = info->data_size;
		char aux[length];
		if (length < block_length) {
			strncpy(aux, text, length);
			strncpy((char *)info->data, aux, length);
		} else {
			strncpy(aux, text, block_length);
			strncpy((char *)info->data, aux, block_length);
		}
		length -= block_length;
		if (length > 0) {
			strcpy(aux, text + block_length);
			strcpy(text, aux);
			node = node->next;
		}
	}
}

/* Function that returns 1 if all of the requirements are met and then write
 * the text, and 0 otherwise. */
int write(doubly_linked_list_t *sal)
{
	int address, ok = 0;
	char buffer;
	scanf("%c", &buffer);
	scanf("%x", &address);	// The starting address
	scanf("%c", &buffer);
	char string[MAX_STRING_SIZE];
	fgets(string, MAX_STRING_SIZE, stdin);
	string[strlen(string) - 1] = '\0';
	int num_bytes = get_text(string);
	if (num_bytes > (int)strlen(string))
		num_bytes = strlen(string);
	// string = the text to be written, of num_bytes size
	dll_node_t *aux = sal->head;
	for (unsigned int i = 0; i < sal->size && ok == 0; i++) {
		info_t *info = (info_t *)aux->data;
		// Search for the block that starts at address
		if (address == info->address) {
			if (check_contiguous(sal, num_bytes, aux) == 1) {
				ok = 1;
				write_in_block(sal, string, aux);
				break;
			}
		} else if (address < info->address) {
			break;
		}
		aux = aux->next;
	}
	if (ok == 0)
		return 0;
	return 1;
}

// Function to print the text, starting with the block stored in node
void read_from_block(doubly_linked_list_t *sal, int num_bytes, dll_node_t *node)
{
	while (num_bytes > 0) {
		info_t *info = (info_t *)node->data;
		int block_length = info->data_size;
		char print[num_bytes];
		if (num_bytes < block_length) {
			strncpy(print, (char *)info->data, num_bytes);
			for (int i = 0; i < num_bytes; i++)
				printf("%c", print[i]);
		} else {
			strncpy(print, (char *)info->data, block_length);
			for (int i = 0; i < block_length; i++)
				printf("%c", print[i]);
		}
		num_bytes -= block_length;
		if (num_bytes > 0)
			node = node->next;
	}
}

/* Function that checks if all of the requirements are met and then prints
 *  the text */
int read(doubly_linked_list_t *sal)
{
	char buffer;
	scanf("%c", &buffer);
	int address, num_bytes, ok = 0;
	// the starting address and the number of bytes to be read
	scanf("%x%d", &address, &num_bytes);
	dll_node_t *aux = sal->head;
	for (unsigned int i = 0; i < sal->size && ok == 0; i++) {
		info_t *info = (info_t *)aux->data;
		// Search for the block that starts at address
		if (address == info->address) {
			if (check_contiguous(sal, num_bytes, aux) == 1) {
				ok = 1;
				read_from_block(sal, num_bytes, aux);
				printf("\n");
				break;
			}
		} else if (address < info->address) {
			break;
		}
		aux = aux->next;
	}
	if (ok == 0)
		return 0;
	return 1;
}

/* Function that frees the memory of the block given as parameter to the
 * command and returns it to the corresponding free list in the array */
void free_func(list_t *sfl, doubly_linked_list_t *sal)
{
	char buffer;
	scanf("%c", &buffer);
	int address;
	scanf("%x", &address);
	int ok = 0;
	unsigned int i;
	dll_node_t *aux = sal->head;
	// Check if the block starting at address has been allocated
	for (i = 0; i < sal->size && ok == 0; i++) {
		info_t *info = (info_t *)aux->data;
		if (info->address > address)
			ok = -1;
		else if (info->address == address)
			ok = 1;
		aux = aux->next;
	}
	if (ok != 1) {
		printf("Invalid free\n");
	} else {
		sfl->free_calls++;
		sfl->allocd_blocks--;
		sfl->free_blocks++;
		i--;
		int ok1 = 0;
		// Remove the node from the allocated list
		dll_node_t *removed = dll_remove_nth_node(sal, i);
		info_t *info_removed = (info_t *)removed->data;
		sfl->allocd_mem -= info_removed->data_size;
		free(info_removed->data);
		// The block to be added in the array of free lists
		info_t *new = malloc(sizeof(info_t));
		DIE(!new, "Error: malloc failed\n");
		new->address = address;
		new->data_size = info_removed->data_size;
		new->data = NULL;
		int i;
		// Adding the node in its corresponding list
		for (i = 0; i < sfl->num_of_lists && ok1 == 0; i++) {
			doubly_linked_list_t *list = sfl->free_list[i];
			info_t *sfl_data = (info_t *)list->head->data;
			if (new->data_size == sfl_data->data_size) {
				dll_node_t *aux = list->head;
				unsigned int j;
				for (j = 0; j < list->size && ok1 == 0; j++) {
					info_t *current_info = (info_t *)aux->data;
					if (current_info->address > new->address)
						ok1 = 1;
					aux = aux->next;
				}
				if (ok1 == 1) {
					dll_add_nth_node(list, j - 1, new);
				} else if (j == list->size && ok1 == 0) {
					dll_add_nth_node(list, j, new);
					ok1 = 1;
				}
			} else if (new->data_size < sfl_data->data_size) {
				add_new_free_list(sfl, i);
				dll_add_nth_node(sfl->free_list[i], 0, new);
				ok1 = 1;
			}
		}
		if (i == sfl->num_of_lists && ok1 == 0) {
			add_new_free_list(sfl, i);
			dll_add_nth_node(sfl->free_list[i], 0, new);
		}
		free(removed->data);
		free(removed);
		free(new->data);
		free(new);
	}
}

// Function to print the list of allocated blocks
void
dll_print_info_list(doubly_linked_list_t *list)
{
	dll_node_t *aux = list->head;
	for (unsigned int i = 0; i < list->size; i++) {
		info_t *data = (info_t *)aux->data;
		printf(" (0x%x - %d)", data->address, data->data_size);
		aux = aux->next;
	}
}

// Function to print all the required information about the program
void dump_memory(list_t *sfl, doubly_linked_list_t *sal)
{
	printf("+++++DUMP+++++\n");
	printf("Total memory: %d bytes\n", sfl->total_mem);
	printf("Total allocated memory: %d bytes\n", sfl->allocd_mem);
	printf("Total free memory: %d bytes\n", sfl->total_mem - sfl->allocd_mem);
	printf("Free blocks: %d\n", sfl->free_blocks);
	printf("Number of allocated blocks: %d\n", sfl->allocd_blocks);
	printf("Number of malloc calls: %d\n", sfl->malloc_calls);
	printf("Number of fragmentations: %d\n", sfl->num_of_fragmentations);
	printf("Number of free calls: %d\n", sfl->free_calls);
	// Print all the free blocks
	for (int i = 0; i < sfl->num_of_lists; i++) {
		dll_node_t *aux = sfl->free_list[i]->head;
		info_t *data = (info_t *)aux->data;
		printf("Blocks with %d bytes - %d free block(s) :", data->data_size,
			   sfl->free_list[i]->size);
		for (unsigned int j = 0; j < sfl->free_list[i]->size; j++) {
			info_t *data = (info_t *)aux->data;
			printf(" 0x%x", data->address);
			aux = aux->next;
		}
		printf("\n");
	}
	printf("Allocated blocks :");
	// If there are no allocated blocks, don't print anything. Otherwise,
	// print the allocated blocks
	if (sal->size != 0)
		dll_print_info_list(sal);
	printf("\n-----DUMP-----\n");
}

int main(void)
{
	list_t *sfl = NULL;
	doubly_linked_list_t *sal = dll_create(sizeof(info_t));
	while (1) {
		char command[MAX_STRING_SIZE];
		scanf("%s", command);
		if (strncmp(command, "INIT_HEAP", 9) == 0) {
			sfl = create();
		} else if (strncmp(command, "MALLOC", 6) == 0) {
			malloc_func(sfl, sal);
		} else if (strncmp(command, "FREE", 4) == 0) {
			free_func(sfl, sal);
		} else if (strncmp(command, "WRITE", 5) == 0) {
			if (write(sal) == 0) {
				printf("Segmentation fault (core dumped)\n");
				dump_memory(sfl, sal);
				destroy_heap(sfl, sal);
				break;
			}
		} else if (strncmp(command, "READ", 4) == 0) {
			if (read(sal) == 0) {
				printf("Segmentation fault (core dumped)\n");
				dump_memory(sfl, sal);
				destroy_heap(sfl, sal);
				break;
			}
		} else if (strncmp(command, "DESTROY_HEAP", 12) == 0) {
			destroy_heap(sfl, sal);
			break;
		} else if (strncmp(command, "DUMP_MEMORY", 11) == 0) {
			dump_memory(sfl, sal);
		}
	}
	return 0;
}
