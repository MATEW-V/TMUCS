/*  NAME: Matthew Vuong
    CSID: mevuong
    NAME and CSID must be the first two lines of each file.

    Q1: 5 marks)

    This question uses the linked-list stack from class.
    The node and stack structs, push() and printStack() are given
    below and are already complete. Do NOT change them.

    Implement the four functions marked "your code here":

    a) int stack_size(stack *st)

       Return the number of nodes in the stack (0 if empty). The
       stack must NOT change.

    b) int push_digits(stack *st, int n)

       n is a non-negative integer. Push each decimal digit of n
       onto the stack, so that printStack() then shows the digits
       in their normal order, first digit on top. For example,
       after push_digits(&myStack, 2026) on an empty stack,
       printStack() shows: 2 0 2 6
       If n is 0, push a single 0. Return the number of digits
       that were pushed.

    c) int pop_n(stack *st, int n, int *sum)

       Removes (and frees) up to n nodes from the top of the
       stack, stopping early if the stack becomes empty. Store
       the sum of the removed values in *sum (0 if nothing was
       removed). Return the number of nodes that were removed.

    d) int clear_stack(stack *st)

       Removes and frees every node in the stack, leaving the
       stack empty (st->first == NULL). Return the number of
       nodes that were freed.

    You may call push() and your other functions from any of
    your functions. Your functions must not leak memory: every
    node that leaves the stack must be freed.

    See the main() function below for examples. Compile with:
    gcc q1.c -o q1
*/

#include <stdio.h>
#include <stdlib.h>

typedef struct node
{
    int value;
    struct node *next;
} node;

typedef struct stack
{
    struct node *first;
} stack;

/* Given: do not change */
void push(stack *st, int val)
{
    node *n = calloc(1, sizeof(node));
    if (n == NULL) exit(1);
    n->value = val;
    n->next = st->first;
    st->first = n;
}

/* Given: do not change */
void printStack(stack *st)
{
    node *n = st->first;
    while (n != NULL) {
        printf("%d ", n->value);
        n = n->next;
    }
    printf("\n");
}

int stack_size(stack *st)
{
    int count=0;
    node *n = st->first;
    while (n != NULL) {
        count++;
        n = n->next;
    }

    return count;
}

int push_digits(stack *st, int n)
{   
    if (n == 0) {
        push(st, n);
        return 1;
    }
    int count = 0;
    while (n>0) {
        push(st, n%10);
        n/=10;
        count++;
    }

    return count;
}

int pop_n(stack *st, int n, int *sum)
{
    *sum = 0;
    int count = 0;

    for (int i = 0; i < n; i++) {
        if (st->first == NULL) {
            break;
        }
        node *temp = st -> first;
        *sum+= temp->value;
        st->first = temp->next;
        free(temp);
        count++;
    }

    return count; 
}

int clear_stack(stack *st)
{
    int sum;
    return pop_n(st, stack_size(st), &sum);
}

int main(void)
{
    stack myStack;
    myStack.first = NULL;
    int s = 99;

    /* stack_size() and push_digits() */
    printf("%d\n", stack_size(&myStack));          // Should be 0
    printf("%d\n", push_digits(&myStack, 2026));   // Should be 4
    printStack(&myStack);                          // Should be 2 0 2 6
    printf("%d\n", stack_size(&myStack));          // Should be 4
    printf("%d\n", push_digits(&myStack, 0));      // Should be 1
    printStack(&myStack);                          // Should be 0 2 0 2 6
    printf("%d\n", stack_size(&myStack));          // Should be 5

    /* pop_n() */
    printf("%d\n", pop_n(&myStack, 2, &s));        // Should be 2
    printf("%d\n", s);                             // Should be 2
    printStack(&myStack);                          // Should be 0 2 6
    printf("%d\n", pop_n(&myStack, 10, &s));       // Should be 3
    printf("%d\n", s);                             // Should be 8
    printStack(&myStack);                          // Should be an empty line
    printf("%d\n", pop_n(&myStack, 1, &s));        // Should be 0
    printf("%d\n", s);                             // Should be 0

    /* clear_stack() */
    printf("%d\n", push_digits(&myStack, 75));     // Should be 2
    printf("%d\n", push_digits(&myStack, 31));     // Should be 2
    printStack(&myStack);                          // Should be 3 1 7 5
    printf("%d\n", clear_stack(&myStack));         // Should be 4
    printStack(&myStack);                          // Should be an empty line
    printf("%d\n", clear_stack(&myStack));         // Should be 0

    return 0;
}
