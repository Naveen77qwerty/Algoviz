/* Four of the linked list files call search() above the line that declares it, which GCC 14 and
   Clang 16 refuse ("conflicting types for 'search'"). This is included before each of them, with
   LIST naming the struct its search() takes, so they build unchanged. */
struct Node;
struct LIST;
struct Node *search(struct LIST *, int);
