#ifndef CATEGORY_TREE_CPP
#define CATEGORY_TREE_CPP

#include "Models.cpp"

struct CategoryNode {
    CategoryInfo data;
    CategoryNode* parent;
    CategoryNode* firstChild;
    CategoryNode* nextSibling;
    CategoryNode(CategoryInfo info, CategoryNode* p = NULL) {
        data = info; parent = p; firstChild = NULL; nextSibling = NULL;
    }
};

// General N-ary Tree with recursive DFS and queue-based BFS.
class CategoryTree {
public:
    CategoryNode* root;
    int count;
    int nextId;

    CategoryTree() {
        CategoryInfo info;
        info.id = 0; info.parentId = -1; info.name = "All Categories";
        root = new CategoryNode(info);
        count = 0;
        nextId = 1;
    }

    CategoryNode* findById(CategoryNode* node, int id) {
        if (node == NULL) return NULL;
        if (node->data.id == id) return node;
        for (CategoryNode* c = node->firstChild; c != NULL; c = c->nextSibling) {
            CategoryNode* found = findById(c, id);
            if (found != NULL) return found;
        }
        return NULL;
    }

    int addCategory(int parentId, string name, int forcedId = -1) {
        CategoryNode* parent = findById(root, parentId);
        if (parent == NULL || name.length() == 0) return -1;

        CategoryInfo info;
        info.id = (forcedId > 0) ? forcedId : nextId++;
        if (info.id >= nextId) nextId = info.id + 1;
        info.parentId = parentId;
        info.name = name;

        CategoryNode* child = new CategoryNode(info, parent);
        if (parent->firstChild == NULL) {
            parent->firstChild = child;
        } else {
            CategoryNode* tail = parent->firstChild;
            while (tail->nextSibling != NULL) tail = tail->nextSibling;
            tail->nextSibling = child;
        }
        count++;
        return info.id;
    }

    bool removeCategory(int id) {
        if (id <= 0) return false;
        CategoryNode* target = findById(root, id);
        if (target == NULL || target->parent == NULL) return false;

        CategoryNode* p = target->parent;
        if (p->firstChild == target) {
            p->firstChild = target->nextSibling;
        } else {
            CategoryNode* prev = p->firstChild;
            while (prev != NULL && prev->nextSibling != target) prev = prev->nextSibling;
            if (prev != NULL) prev->nextSibling = target->nextSibling;
        }
        count--;
        return true;
    }

    void printDFS(CategoryNode* node, int depth) {
        if (node == NULL) return;
        if (node->data.id != 0) {
            for (int i = 0; i < depth; i++) cout << "    ";
            cout << "|-- [" << node->data.id << "] " << node->data.name << "\n";
        }
        int nextDepth = (node->data.id == 0) ? 0 : depth + 1;
        for (CategoryNode* c = node->firstChild; c != NULL; c = c->nextSibling) {
            printDFS(c, nextDepth);
        }
    }

    void printBFS() {
        CategoryNode* q[MAX];
        int lvl[MAX];
        int front = 0, rear = 0;
        for (CategoryNode* c = root->firstChild; c != NULL && rear < MAX; c = c->nextSibling) {
            q[rear] = c; lvl[rear] = 1; rear++;
        }
        int curLevel = 0;
        while (front < rear) {
            CategoryNode* cur = q[front];
            int l = lvl[front];
            front++;
            if (l != curLevel) {
                if (curLevel > 0) cout << "\n";
                cout << "  Level " << l << ": ";
                curLevel = l;
            } else {
                cout << ", ";
            }
            cout << "[" << cur->data.id << "] " << cur->data.name;
            for (CategoryNode* c = cur->firstChild; c != NULL && rear < MAX; c = c->nextSibling) {
                q[rear] = c; lvl[rear] = l + 1; rear++;
            }
        }
        cout << "\n";
    }

    void collectSubtreeIds(CategoryNode* node, int ids[], int& n) {
        if (node == NULL || n >= MAX) return;
        if (node->data.id > 0) ids[n++] = node->data.id;
        for (CategoryNode* c = node->firstChild; c != NULL; c = c->nextSibling) {
            collectSubtreeIds(c, ids, n);
        }
    }

    void seedDefaults() {
        int e = addCategory(0, "Electronics");
        addCategory(e, "Laptops");
        addCategory(e, "Smartphones");
        int v = addCategory(0, "Vehicles");
        addCategory(v, "Cars");
        addCategory(v, "Motorcycles");
        int h = addCategory(0, "Home & Living");
        addCategory(h, "Furniture");
    }
};

#endif
