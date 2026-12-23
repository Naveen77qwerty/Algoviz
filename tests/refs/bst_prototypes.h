/* BinarySearchTree.c calls successor() and predecessor() above the lines that declare them, which
   GCC 14 and Clang 16 refuse. This is included before it so it builds unchanged. */
struct Node;
int successor(struct Node *);
int predecessor(struct Node *);
