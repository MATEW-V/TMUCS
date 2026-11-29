#include <stdio.h>
#include <stdlib.h>

typedef struct Node {
    int value;
    struct Node *next;
    struct Node *prev;
} Node;

static Node *create_node(int value) {
    Node *node = malloc(sizeof(Node));
    if (!node) {
        perror("malloc failed");
        exit(EXIT_FAILURE);
    }
    node->value = value;
    node->next = NULL;
    node->prev = NULL;
    return node;
}

static size_t count_nodes(const Node *head) {
    if (!head) {
        return 0;
    }
    size_t count = 0;
    const Node *curr = head;
    do {
        count++;
        curr = curr->next;
    } while (curr != head);
    return count;
}

Node *add_node(Node *head, int value) {
    Node *new_node = create_node(value);

    if (!head) {
        new_node->next = new_node;
        new_node->prev = new_node;
        return new_node;
    }

    Node *tail = head->prev;
    new_node->next = head;
    new_node->prev = tail;
    tail->next = new_node;
    head->prev = new_node;

    return head;
}

int remove_value(Node **head, int value) {
    if (!head || !*head) {
        return 0;
    }

    size_t total = count_nodes(*head);
    Node *curr = *head;
    int removed = 0;

    for (size_t i = 0; i < total; i++) {
        Node *next_node = curr->next;

        if (curr->value == value) {
            if (curr->next == curr) {
                free(curr);
                *head = NULL;
                removed++;
                break;
            }

            curr->prev->next = curr->next;
            curr->next->prev = curr->prev;

            if (*head == curr) {
                *head = next_node;
            }

            free(curr);
            removed++;
        }

        curr = next_node;
    }

    return removed;
}

void print_list(const Node *head) {
    if (!head) {
        printf("[empty]\n");
        return;
    }

    const Node *curr = head;
    do {
        printf("%d ", curr->value);
        curr = curr->next;
    } while (curr != head);
    printf("\n");
}

static void free_list(Node **head) {
    if (!head || !*head) {
        return;
    }

    Node *curr = *head;
    Node *start = *head;
    do {
        Node *next_node = curr->next;
        free(curr);
        curr = next_node;
    } while (curr != start);

    *head = NULL;
}

int main(void) {
    Node *list = NULL;

    printf("Initial list:\n");
    print_list(list);

    list = add_node(list, 10);
    list = add_node(list, 20);
    list = add_node(list, 10);
    list = add_node(list, 30);
    list = add_node(list, 10);
    list = add_node(list, 40);

    printf("\nAfter adding nodes:\n");
    print_list(list);

    int removed_tens = remove_value(&list, 10);
    printf("\nRemoved %d node(s) with value 10:\n", removed_tens);
    print_list(list);

    int removed_missing = remove_value(&list, 99);
    printf("\nAttempted to remove 99 (removed %d):\n", removed_missing);
    print_list(list);

    printf("\nRemoving 20, 30, and 40:\n");
    remove_value(&list, 20);
    remove_value(&list, 30);
    remove_value(&list, 40);
    print_list(list);

    free_list(&list);
    return 0;
}