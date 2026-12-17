#ifndef CATEGORY_TREE_CPP
#define CATEGORY_TREE_CPP

#include "Models.cpp"

struct CategoryNode {
    CategoryInfo data;
    CategoryNode* parent;
    CategoryNode* firstChild;
    CategoryNode* nextSibling;

    CategoryNode(const CategoryInfo& info, CategoryNode* p = nullptr)
        : data(info), parent(p), firstChild(nullptr), nextSibling(nullptr) {}
};

// General N-ary Tree (First-Child / Next-Sibling) with recursive traversals.
class CategoryTree {
private:
    CategoryNode* root_;
    int categoryCount_;
    int nextCategoryId_;

    static void attachChild(CategoryNode* parent, CategoryNode* child) {
        child->parent = parent;
        child->nextSibling = nullptr;
        if (!parent->firstChild) {
            parent->firstChild = child;
            return;
        }
        CategoryNode* tail = parent->firstChild;
        while (tail->nextSibling) tail = tail->nextSibling;
        tail->nextSibling = child;
    }

    // Recursion: walk firstChild -> nextSibling in the category tree.
    CategoryNode* findByIdRec(CategoryNode* node, int categoryId) const {
        if (!node) return nullptr;
        if (node->data.categoryId == categoryId) return node;
        for (CategoryNode* c = node->firstChild; c; c = c->nextSibling) {
            CategoryNode* found = findByIdRec(c, categoryId);
            if (found) return found;
        }
        return nullptr;
    }

    CategoryNode* findByNameRec(CategoryNode* node, const string& lowerName) const {
        if (!node) return nullptr;
        if (node->data.categoryId != 0 && toLowerText(node->data.name) == lowerName) return node;
        for (CategoryNode* c = node->firstChild; c; c = c->nextSibling) {
            CategoryNode* found = findByNameRec(c, lowerName);
            if (found) return found;
        }
        return nullptr;
    }

    void formatTreeRec(const CategoryNode* node, int depth, string& out) const {
        if (!node) return;
        if (node->data.categoryId != 0) {
            for (int i = 0; i < depth; i++) out += "    ";
            out += "|-- [" + to_string(node->data.categoryId) + "] " + node->data.name;
            if (!node->data.description.empty()) out += " (" + node->data.description + ")";
            out += "\n";
        }
        int nextDepth = (node->data.categoryId == 0) ? 0 : (depth + 1);
        for (const CategoryNode* c = node->firstChild; c; c = c->nextSibling) {
            formatTreeRec(c, nextDepth, out);
        }
    }

    void collectIdsRec(const CategoryNode* node, int* outIds, int& idx) const {
        if (!node) return;
        if (node->data.categoryId > 0) outIds[idx++] = node->data.categoryId;
        for (const CategoryNode* c = node->firstChild; c; c = c->nextSibling) {
            collectIdsRec(c, outIds, idx);
        }
    }

    void exportPreOrderRec(const CategoryNode* node, CategoryInfo* outArr, int& idx) const {
        if (!node) return;
        if (node->data.categoryId > 0) outArr[idx++] = node->data;
        for (const CategoryNode* c = node->firstChild; c; c = c->nextSibling) {
            exportPreOrderRec(c, outArr, idx);
        }
    }

    int countNodesRec(const CategoryNode* node) const {
        if (!node) return 0;
        int count = (node->data.categoryId > 0) ? 1 : 0;
        for (const CategoryNode* c = node->firstChild; c; c = c->nextSibling) {
            count += countNodesRec(c);
        }
        return count;
    }

    int heightRec(const CategoryNode* node) const {
        if (!node) return 0;
        int maxH = 0;
        for (const CategoryNode* c = node->firstChild; c; c = c->nextSibling) {
            int h = heightRec(c);
            if (h > maxH) maxH = h;
        }
        return (node->data.categoryId == 0) ? maxH : (1 + maxH);
    }

    void destroySubtreeRec(CategoryNode* node) {
        if (!node) return;
        CategoryNode* child = node->firstChild;
        while (child) {
            CategoryNode* next = child->nextSibling;
            destroySubtreeRec(child);
            child = next;
        }
        delete node;
    }

public:
    CategoryTree() : categoryCount_(0), nextCategoryId_(1) {
        root_ = new CategoryNode(CategoryInfo{0, -1, "All Categories", "Root"});
    }

    ~CategoryTree() { destroySubtreeRec(root_); }

    void clear() {
        CategoryNode* child = root_->firstChild;
        while (child) {
            CategoryNode* next = child->nextSibling;
            destroySubtreeRec(child);
            child = next;
        }
        root_->firstChild = nullptr;
        categoryCount_ = 0;
        nextCategoryId_ = 1;
    }

    void seedDefaultCategories() {
        clear();
        int elec = addCategory(0, "Electronics", "Gadgets, computing, and consumer tech");
        addCategory(elec, "Laptops & Computers", "Workstations, ultrabooks, and PCs");
        addCategory(elec, "Smartphones", "Flagship and unlocked mobile devices");
        addCategory(elec, "Cameras & Audio", "DSLR cameras, lenses, and headphones");

        int veh = addCategory(0, "Vehicles", "Cars, bikes, and automotive parts");
        addCategory(veh, "Cars", "Sedans, SUVs, and classic cars");
        addCategory(veh, "Motorcycles", "Sports bikes and cruisers");

        int col = addCategory(0, "Collectibles & Art", "Rare coins, art, and antiques");
        addCategory(col, "Rare Coins", "Historical and commemorative coins");
        addCategory(col, "Fine Art", "Paintings, calligraphy, and sculptures");
        addCategory(col, "Vintage Watches", "Mechanical and collector timepieces");

        int home = addCategory(0, "Home & Living", "Furniture and home appliances");
        addCategory(home, "Furniture", "Chairs, desks, and living room sets");
        addCategory(home, "Home Appliances", "Kitchen and smart home appliances");
    }

    int addCategory(int parentCategoryId, const string& name,
                    const string& description = "", string* outError = nullptr) {
        string cleanName = trimText(name);
        if (cleanName.empty()) { failMsg(outError, "Category name cannot be empty."); return -1; }
        if (parentCategoryId < 0) parentCategoryId = 0;

        CategoryNode* parent = findByIdRec(root_, parentCategoryId);
        if (!parent) { failMsg(outError, "Parent category ID " + to_string(parentCategoryId) + " not found."); return -1; }

        string lower = toLowerText(cleanName);
        for (CategoryNode* sib = parent->firstChild; sib; sib = sib->nextSibling) {
            if (toLowerText(sib->data.name) == lower) {
                failMsg(outError, "Category '" + cleanName + "' already exists under '" + parent->data.name + "'.");
                return -1;
            }
        }

        int id = nextCategoryId_++;
        attachChild(parent, new CategoryNode(CategoryInfo{id, parentCategoryId, cleanName, trimText(description)}));
        categoryCount_++;
        return id;
    }

    bool insertLoadedCategory(const CategoryInfo& info) {
        if (info.categoryId <= 0 || trimText(info.name).empty()) return false;
        if (findByIdRec(root_, info.categoryId)) return false;

        int parentId = (info.parentCategoryId < 0) ? 0 : info.parentCategoryId;
        CategoryNode* parent = findByIdRec(root_, parentId);
        if (!parent) {
            parent = root_;
            parentId = 0;
        }

        CategoryInfo copy = info;
        copy.parentCategoryId = parentId;
        attachChild(parent, new CategoryNode(copy));
        categoryCount_++;
        if (info.categoryId >= nextCategoryId_) nextCategoryId_ = info.categoryId + 1;
        return true;
    }

    bool removeCategorySubtree(int categoryId, string* outError = nullptr) {
        if (categoryId <= 0) return failMsg(outError, "Cannot remove the root category.");
        CategoryNode* target = findByIdRec(root_, categoryId);
        if (!target || !target->parent) return failMsg(outError, "Category ID " + to_string(categoryId) + " not found.");

        CategoryNode* parent = target->parent;
        if (parent->firstChild == target) {
            parent->firstChild = target->nextSibling;
        } else {
            CategoryNode* prev = parent->firstChild;
            while (prev && prev->nextSibling != target) prev = prev->nextSibling;
            if (prev) prev->nextSibling = target->nextSibling;
        }

        categoryCount_ -= countNodesRec(target);
        if (categoryCount_ < 0) categoryCount_ = 0;
        destroySubtreeRec(target);
        return true;
    }

    const CategoryNode* findCategoryById(int categoryId) const { return findByIdRec(root_, categoryId); }

    const CategoryNode* findCategoryByName(const string& name) const {
        string lower = toLowerText(name);
        return lower.empty() ? nullptr : findByNameRec(root_, lower);
    }

    string getCategoryPath(int categoryId) const {
        const CategoryNode* cur = findByIdRec(root_, categoryId);
        if (!cur || cur->data.categoryId == 0) return "Uncategorized";

        string path = cur->data.name;
        for (cur = cur->parent; cur && cur->data.categoryId != 0; cur = cur->parent) {
            path = cur->data.name + " > " + path;
        }
        return path;
    }

    string formatCategoryTree() const {
        if (categoryCount_ == 0) return "(No categories defined)\n";
        string out;
        formatTreeRec(root_, 0, out);
        return out;
    }

    // BFS / Level-Order Traversal (using a queue): lists categories level by level.
    string formatCategoryTreeBFS() const {
        if (categoryCount_ == 0) return "(No categories defined)\n";
        int cap = categoryCount_ + 1;
        const CategoryNode** queue = new const CategoryNode*[cap];
        int* levels = new int[cap];
        int front = 0, rear = 0;

        for (const CategoryNode* c = root_->firstChild; c; c = c->nextSibling) {
            queue[rear] = c;
            levels[rear] = 1;
            rear++;
        }

        string out;
        int currentLevel = 0;
        while (front < rear) {
            const CategoryNode* cur = queue[front];
            int lvl = levels[front];
            front++;

            if (lvl != currentLevel) {
                if (currentLevel > 0) out += "\n";
                out += "  Level " + to_string(lvl) + ": ";
                currentLevel = lvl;
            } else {
                out += ", ";
            }
            out += "[" + to_string(cur->data.categoryId) + "] " + cur->data.name;

            for (const CategoryNode* child = cur->firstChild; child; child = child->nextSibling) {
                queue[rear] = child;
                levels[rear] = lvl + 1;
                rear++;
            }
        }
        out += "\n";

        delete[] levels;
        delete[] queue;
        return out;
    }

    int getSubtreeCategoryIds(int categoryId, int*& outCategoryIds) const {
        const CategoryNode* target = findByIdRec(root_, categoryId);
        int total = countNodesRec(target);
        if (total <= 0) { outCategoryIds = nullptr; return 0; }
        outCategoryIds = new int[total];
        int idx = 0;
        collectIdsRec(target, outCategoryIds, idx);
        return idx;
    }

    int getCategoryCount() const { return categoryCount_; }
    int getTreeHeight() const { return heightRec(root_); }

    int exportAllCategories(CategoryInfo*& outCategories) const {
        if (categoryCount_ <= 0) { outCategories = nullptr; return 0; }
        outCategories = new CategoryInfo[categoryCount_];
        int idx = 0;
        exportPreOrderRec(root_, outCategories, idx);
        return idx;
    }
};

#endif
