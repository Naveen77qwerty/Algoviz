// Iterative Binary Tree Traversals (Dedicated File)
//
// Iterative traversals simulate the recursive call stack explicitly.
// This prevents stack overflow when trees are extremely deep or degenerated
// (skewed) into linked lists (where depth can reach 10^5+ nodes).
//
// Algorithms Implemented:
// 1. Iterative Pre-order (Root -> Left -> Right):
//    - Use an explicit stack. Push root.
//    - Pop top node, visit it.
//    - Push right child first, then left child (so left child is popped first).
//    - Time: O(N), Space: O(H) auxiliary stack space.
//
// 2. Iterative In-order (Left -> Root -> Right):
//    - Traverse left subtree by pushing current node and setting curr = curr->left
//      until curr is NULL.
//    - Pop node from stack, visit it.
//    - Set curr = popped->right to explore right subtree.
//    - Time: O(N), Space: O(H) auxiliary stack space.
//
// 3. Iterative Post-order (Left -> Right -> Root):
//    - Method A (Two Stacks):
//        Push root to S1. While S1 not empty: pop node, push to S2, push left
//        child to S1, push right child to S1. Finally pop all nodes from S2
//        and visit them.
//        Time: O(N), Space: O(N).
//    - Method B (Single Stack with lastVisited pointer):
//        Push nodes while traversing left. When curr is NULL, peek stack top.
//        If right child exists and hasn't been visited yet, move to right child.
//        Else pop and visit node, marking it as lastVisited.
//        Time: O(N), Space: O(H).
//
// 4. Iterative Level-order (Breadth-First Search / BFS):
//    - Uses a FIFO queue. Enqueue root.
//    - While queue is not empty: dequeue node, visit it, enqueue left child,
//      enqueue right child.
//    - Time: O(N), Space: O(W) where W is maximum tree width (O(N) for complete tree).
//
// 5. Morris Traversal (In-order & Pre-order in O(1) Auxiliary Space):
//    - Modifies tree pointers temporarily using Threaded Binary Tree concept
//      (finding inorder predecessor and pointing its right child to current node).
//    - Restores the original tree structure upon second visit.
//    - Time: O(N), Space: O(1) auxiliary space!
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct TreeNode {
  int data;
  struct TreeNode *left;
  struct TreeNode *right;
} TreeNode;

TreeNode *createNode(int data) {
  TreeNode *node = (TreeNode *)malloc(sizeof(TreeNode));
  if (!node) {
    perror("Allocation failure");
    exit(EXIT_FAILURE);
  }
  node->data = data;
  node->left = NULL;
  node->right = NULL;
  return node;
}

// ---------------- Stack Implementation for TreeNode* ----------------
typedef struct Stack {
  TreeNode **items;
  int top;
  int capacity;
} Stack;

Stack *createStack(int capacity) {
  Stack *s = (Stack *)malloc(sizeof(Stack));
  s->capacity = capacity;
  s->top = -1;
  s->items = (TreeNode **)malloc(sizeof(TreeNode *) * capacity);
  return s;
}

bool isStackEmpty(Stack *s) { return s->top == -1; }

void push(Stack *s, TreeNode *node) {
  if (s->top == s->capacity - 1) {
    int newCapacity = s->capacity * 2;
    TreeNode **items = (TreeNode **)realloc(s->items, sizeof(TreeNode *) * newCapacity);
    if (items == NULL) {
      free(s->items);
      free(s);
      fprintf(stderr, "Could not grow traversal stack.\n");
      exit(EXIT_FAILURE);
    }
    s->items = items;
    s->capacity = newCapacity;
  }
  s->items[++s->top] = node;
}

TreeNode *pop(Stack *s) {
  if (isStackEmpty(s))
    return NULL;
  return s->items[s->top--];
}

TreeNode *peek(Stack *s) {
  if (isStackEmpty(s))
    return NULL;
  return s->items[s->top];
}

void freeStack(Stack *s) {
  free(s->items);
  free(s);
}

// ---------------- Queue Implementation for TreeNode* ----------------
typedef struct QueueNode {
  TreeNode *treeNode;
  struct QueueNode *next;
} QueueNode;

typedef struct Queue {
  QueueNode *front;
  QueueNode *rear;
  int size;
} Queue;

Queue *createQueue() {
  Queue *q = (Queue *)malloc(sizeof(Queue));
  q->front = q->rear = NULL;
  q->size = 0;
  return q;
}

bool isQueueEmpty(Queue *q) { return q->size == 0; }

void enqueue(Queue *q, TreeNode *node) {
  QueueNode *qn = (QueueNode *)malloc(sizeof(QueueNode));
  qn->treeNode = node;
  qn->next = NULL;
  if (q->rear == NULL) {
    q->front = q->rear = qn;
  } else {
    q->rear->next = qn;
    q->rear = qn;
  }
  q->size++;
}

TreeNode *dequeue(Queue *q) {
  if (isQueueEmpty(q))
    return NULL;
  QueueNode *temp = q->front;
  TreeNode *node = temp->treeNode;
  q->front = q->front->next;
  if (q->front == NULL)
    q->rear = NULL;
  free(temp);
  q->size--;
  return node;
}

void freeQueue(Queue *q) {
  while (!isQueueEmpty(q)) {
    dequeue(q);
  }
  free(q);
}

// ---------------- Iterative Traversals ----------------

// Iterative Pre-order: Root -> Left -> Right
void preOrderIterative(TreeNode *root) {
  if (root == NULL)
    return;

  Stack *s = createStack(32);
  push(s, root);

  while (!isStackEmpty(s)) {
    TreeNode *curr = pop(s);
    printf("%d ", curr->data);

    // Push right first so that left is popped and visited first
    if (curr->right)
      push(s, curr->right);
    if (curr->left)
      push(s, curr->left);
  }

  freeStack(s);
}

// Iterative In-order: Left -> Root -> Right
void inOrderIterative(TreeNode *root) {
  if (root == NULL)
    return;

  Stack *s = createStack(32);
  TreeNode *curr = root;

  while (curr != NULL || !isStackEmpty(s)) {
    // Reach the leftmost node of current subtree
    while (curr != NULL) {
      push(s, curr);
      curr = curr->left;
    }

    // curr must be NULL at this point
    curr = pop(s);
    printf("%d ", curr->data);

    // We have visited the node and its left subtree; now visit right subtree
    curr = curr->right;
  }

  freeStack(s);
}

// Iterative Post-order (Two Stacks): Left -> Right -> Root
void postOrderIterativeTwoStacks(TreeNode *root) {
  if (root == NULL)
    return;

  Stack *s1 = createStack(32);
  Stack *s2 = createStack(32);

  push(s1, root);
  while (!isStackEmpty(s1)) {
    TreeNode *curr = pop(s1);
    push(s2, curr);

    if (curr->left)
      push(s1, curr->left);
    if (curr->right)
      push(s1, curr->right);
  }

  // S2 contains nodes in reverse post-order (Root -> Right -> Left),
  // popping them produces Post-order (Left -> Right -> Root)
  while (!isStackEmpty(s2)) {
    TreeNode *curr = pop(s2);
    printf("%d ", curr->data);
  }

  freeStack(s1);
  freeStack(s2);
}

// Iterative Post-order (Single Stack with lastVisited pointer)
void postOrderIterativeOneStack(TreeNode *root) {
  if (root == NULL)
    return;

  Stack *s = createStack(32);
  TreeNode *curr = root;
  TreeNode *lastVisited = NULL;

  while (curr != NULL || !isStackEmpty(s)) {
    if (curr != NULL) {
      push(s, curr);
      curr = curr->left;
    } else {
      TreeNode *peekNode = peek(s);
      // If right child exists and traversing from left child, move right
      if (peekNode->right != NULL && lastVisited != peekNode->right) {
        curr = peekNode->right;
      } else {
        printf("%d ", peekNode->data);
        lastVisited = pop(s);
      }
    }
  }

  freeStack(s);
}

// Iterative Level-order (BFS with Queue)
void levelOrderIterative(TreeNode *root) {
  if (root == NULL)
    return;

  Queue *q = createQueue();
  enqueue(q, root);

  while (!isQueueEmpty(q)) {
    TreeNode *curr = dequeue(q);
    printf("%d ", curr->data);

    if (curr->left)
      enqueue(q, curr->left);
    if (curr->right)
      enqueue(q, curr->right);
  }

  freeQueue(q);
}

// Morris In-order Traversal: O(1) Auxiliary Space
void morrisInOrder(TreeNode *root) {
  TreeNode *curr = root;

  while (curr != NULL) {
    if (curr->left == NULL) {
      printf("%d ", curr->data);
      curr = curr->right;
    } else {
      // Find the inorder predecessor of curr
      TreeNode *pre = curr->left;
      while (pre->right != NULL && pre->right != curr) {
        pre = pre->right;
      }

      if (pre->right == NULL) {
        // Establish thread: make curr the right child of predecessor
        pre->right = curr;
        curr = curr->left;
      } else {
        // Thread already exists: revert changes, visit curr, move right
        pre->right = NULL;
        printf("%d ", curr->data);
        curr = curr->right;
      }
    }
  }
}

// Morris Pre-order Traversal: O(1) Auxiliary Space
void morrisPreOrder(TreeNode *root) {
  TreeNode *curr = root;

  while (curr != NULL) {
    if (curr->left == NULL) {
      printf("%d ", curr->data);
      curr = curr->right;
    } else {
      TreeNode *pre = curr->left;
      while (pre->right != NULL && pre->right != curr) {
        pre = pre->right;
      }

      if (pre->right == NULL) {
        // Visit before going to left child in preorder
        printf("%d ", curr->data);
        pre->right = curr;
        curr = curr->left;
      } else {
        pre->right = NULL;
        curr = curr->right;
      }
    }
  }
}

void freeTree(TreeNode *root) {
  if (root == NULL)
    return;
  freeTree(root->left);
  freeTree(root->right);
  free(root);
}

int main() {
  printf("====================================================\n");
  printf("  Iterative Binary Tree Traversal (C Implementation)\n");
  printf("====================================================\n\n");

  /*
  Sample Tree Structure:
            1
          /   \
         2     3
        / \   / \
       4   5 6   7
  */
  TreeNode *root = createNode(1);
  root->left = createNode(2);
  root->right = createNode(3);
  root->left->left = createNode(4);
  root->left->right = createNode(5);
  root->right->left = createNode(6);
  root->right->right = createNode(7);

  printf("Tree Structure:\n");
  printf("         1         \n");
  printf("       /   \\       \n");
  printf("      2     3      \n");
  printf("     / \\   / \\     \n");
  printf("    4   5 6   7    \n\n");

  printf("Pre-order Iterative (Stack)            : ");
  preOrderIterative(root);
  printf("\n");

  printf("In-order Iterative  (Stack)            : ");
  inOrderIterative(root);
  printf("\n");

  printf("Post-order Iterative (2 Stacks)        : ");
  postOrderIterativeTwoStacks(root);
  printf("\n");

  printf("Post-order Iterative (1 Stack)         : ");
  postOrderIterativeOneStack(root);
  printf("\n");

  printf("Level-order Iterative (BFS Queue)      : ");
  levelOrderIterative(root);
  printf("\n");

  printf("Morris In-order     (O(1) Aux Space)   : ");
  morrisInOrder(root);
  printf("\n");

  printf("Morris Pre-order    (O(1) Aux Space)   : ");
  morrisPreOrder(root);
  printf("\n\n");

  freeTree(root);
  printf("Memory freed successfully.\n");
  return 0;
}
