/*  NAME: 
    CSID: 
    NAME and CSID must be the first two lines of each file.

    Q2: 5 marks)

    Write a C program below in main() that accepts exactly two
    integers as command line arguments:

        ./q2 WIDTH HEIGHT

    The program draws a hollow rectangle that is WIDTH characters
    wide and HEIGHT lines tall. Characters on the border (the
    first and last line, and the first and last column) are #.
    All other characters are a dot (.). There are no spaces.

    After the rectangle, print how many # and how many . were
    printed, in exactly this format:

        border: X, inside: Y

    Special cases:
    - If there are not exactly two arguments, print
          usage: q2 WIDTH HEIGHT
      to stderr and return 1.
    - If WIDTH or HEIGHT is less than 2, print "size too small"
      to stderr and return 1.

    You may assume every argument is a valid integer.
    No dynamic memory or files are needed for this question.

    Examples:
    > ./q2 5 3
    #####
    #...#
    #####
    border: 12, inside: 3
    > ./q2 2 2
    ##
    ##
    border: 4, inside: 0
    > ./q2 1 4
    size too small
    > ./q2 5
    usage: q2 WIDTH HEIGHT

    Compile with:
    gcc q2.c -o q2
*/

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char* argv[]) // Update this signature to accept arguments
{
    if (argc < 2) {
        printf("usage q2 WIDTH HEIGHT\n");
    }

    int x = atoi(argv[1]);
    int y = atoi(argv[2]);
    int b = 0;
    int in = 0;

    if (x < 2 || y < 2) {
        printf("size to small\n");
    }

    for (int j = 0; j < y; j++) {
        for (int i = 0; i<x; i++) {
                if (j == 0 || j == y-1) {
                    printf("#");
                    b++;
                } else {
                    if (i==0 || i == x-1) {
                        printf("#");\
                        b++;
                    } else {
                        printf(".");
                        in++;
                    }
                }
        }
        printf("\n");
    }
    printf("Border: %d, Inside: %d\n", b, in);
}
