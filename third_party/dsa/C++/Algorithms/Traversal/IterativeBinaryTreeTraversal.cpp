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
//      until curr is nullptr.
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
//        Push nodes while traversing left. When curr is nullptr, peek stack top.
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
#include <iostream>
#include <queue>
#include <stack>
#include <vector>

using namespace std;

struct TreeNode {
    int data;
    TreeNode *left;
    TreeNode *right;

    TreeNode(int val) : data(val), left(nullptr), right(nullptr) {}
};

// Iterative Pre-order: Root -> Left -> Right
void preOrderIterative(TreeNode *root) {
    if (!root) return;

    stack<TreeNode *> s;
    s.push(root);

    while (!s.empty()) {
        TreeNode *curr = s.top();
        s.pop();

        cout << curr->data << " ";

        // Push right child first so left child is processed first
        if (curr->right)
            s.push(curr->right);
        if (curr->left)
            s.push(curr->left);
    }
}

// Iterative In-order: Left -> Root -> Right
void inOrderIterative(TreeNode *root) {
    if (!root) return;

    stack<TreeNode *> s;
    TreeNode *curr = root;

    while (curr != nullptr || !s.empty()) {
        while (curr != nullptr) {
            s.push(curr);
            curr = curr->left;
        }

        curr = s.top();
        s.pop();

        cout << curr->data << " ";

        curr = curr->right;
    }
}

// Iterative Post-order using Two Stacks: Left -> Right -> Root
void postOrderIterativeTwoStacks(TreeNode *root) {
    if (!root) return;

    stack<TreeNode *> s1;
    stack<TreeNode *> s2;

    s1.push(root);
    while (!s1.empty()) {
        TreeNode *curr = s1.top();
        s1.pop();
        s2.push(curr);

        if (curr->left)
            s1.push(curr->left);
        if (curr->right)
            s1.push(curr->right);
    }

    while (!s2.empty()) {
        cout << s2.top()->data << " ";
        s2.pop();
    }
}

// Iterative Post-order using Single Stack
void postOrderIterativeOneStack(TreeNode *root) {
    if (!root) return;

    stack<TreeNode *> s;
    TreeNode *curr = root;
    TreeNode *lastVisited = nullptr;

    while (curr != nullptr || !s.empty()) {
        if (curr != nullptr) {
            s.push(curr);
            curr = curr->left;
        } else {
            TreeNode *peekNode = s.top();
            if (peekNode->right != nullptr && lastVisited != peekNode->right) {
                curr = peekNode->right;
            } else {
                cout << peekNode->data << " ";
                lastVisited = peekNode;
                s.pop();
            }
        }
    }
}

// Iterative Level-order (BFS Queue)
void levelOrderIterative(TreeNode *root) {
    if (!root) return;

    queue<TreeNode *> q;
    q.push(root);

    while (!q.empty()) {
        TreeNode *curr = q.front();
        q.pop();

        cout << curr->data << " ";

        if (curr->left)
            q.push(curr->left);
        if (curr->right)
            q.push(curr->right);
    }
}

// Morris In-order Traversal: O(1) Auxiliary Space
void morrisInOrder(TreeNode *root) {
    TreeNode *curr = root;

    while (curr != nullptr) {
        if (curr->left == nullptr) {
            cout << curr->data << " ";
            curr = curr->right;
        } else {
            TreeNode *pre = curr->left;
            while (pre->right != nullptr && pre->right != curr) {
                pre = pre->right;
            }

            if (pre->right == nullptr) {
                pre->right = curr;
                curr = curr->left;
            } else {
                pre->right = nullptr;
                cout << curr->data << " ";
                curr = curr->right;
            }
        }
    }
}

// Morris Pre-order Traversal: O(1) Auxiliary Space
void morrisPreOrder(TreeNode *root) {
    TreeNode *curr = root;

    while (curr != nullptr) {
        if (curr->left == nullptr) {
            cout << curr->data << " ";
            curr = curr->right;
        } else {
            TreeNode *pre = curr->left;
            while (pre->right != nullptr && pre->right != curr) {
                pre = pre->right;
            }

            if (pre->right == nullptr) {
                cout << curr->data << " ";
                pre->right = curr;
                curr = curr->left;
            } else {
                pre->right = nullptr;
                curr = curr->right;
            }
        }
    }
}

void freeTree(TreeNode *root) {
    if (!root) return;
    freeTree(root->left);
    freeTree(root->right);
    delete root;
}

int main() {
    cout << "====================================================\n";
    cout << "  Iterative Binary Tree Traversal (C++ Demo)        \n";
    cout << "====================================================\n\n";

    /*
    Sample Tree Structure:
              1
            /   \
           2     3
          / \   / \
         4   5 6   7
    */
    TreeNode *root = new TreeNode(1);
    root->left = new TreeNode(2);
    root->right = new TreeNode(3);
    root->left->left = new TreeNode(4);
    root->left->right = new TreeNode(5);
    root->right->left = new TreeNode(6);
    root->right->right = new TreeNode(7);

    cout << "Tree Structure:\n";
    cout << "         1         \n";
    cout << "       /   \\       \n";
    cout << "      2     3      \n";
    cout << "     / \\   / \\     \n";
    cout << "    4   5 6   7    \n\n";

    cout << "Pre-order Iterative (Stack)            : ";
    preOrderIterative(root);
    cout << "\n";

    cout << "In-order Iterative  (Stack)            : ";
    inOrderIterative(root);
    cout << "\n";

    cout << "Post-order Iterative (2 Stacks)        : ";
    postOrderIterativeTwoStacks(root);
    cout << "\n";

    cout << "Post-order Iterative (1 Stack)         : ";
    postOrderIterativeOneStack(root);
    cout << "\n";

    cout << "Level-order Iterative (BFS Queue)      : ";
    levelOrderIterative(root);
    cout << "\n";

    cout << "Morris In-order     (O(1) Aux Space)   : ";
    morrisInOrder(root);
    cout << "\n";

    cout << "Morris Pre-order    (O(1) Aux Space)   : ";
    morrisPreOrder(root);
    cout << "\n\n";

    freeTree(root);
    cout << "Memory freed successfully.\n";
    return 0;
}
