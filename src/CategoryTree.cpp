// ============================================================================
// File: src/CategoryTree.cpp
// Project: Online Auction Management System (CS-222 DSA Semester Project)
// Feature: Feature 2 — Auction Item Listing & Category Hierarchy
// DSA Concepts:
//   - General N-ary Tree (First-Child / Next-Sibling pointer representation)
//   - Recursion (search, pre-order traversal, subtree ID collection, node
//     counting, tree height, and post-order memory cleanup)
// ============================================================================

#include "CategoryTree.h"
#include <cctype>

using namespace std;

// Helper to trim leading and trailing whitespace
static string trimCategoryText(const string& text) {
    size_t start = 0;
    while (start < text.length() && isspace((unsigned char)text[start])) {
        start++;
    }
    size_t end = text.length();
    while (end > start && isspace((unsigned char)text[end - 1])) {
        end--;
    }
    return text.substr(start, end - start);
}

// Helper to trim and lowercase a category name
static string toLowerCase(const string& text) {
    string out = trimCategoryText(text);
    for (size_t i = 0; i < out.length(); i++) {
        out[i] = (char)tolower((unsigned char)out[i]);
    }
    return out;
}

// Appends childNode at the end of parentNode's child chain to keep insertion order
static void attachChildNode(CategoryNode* parentNode, CategoryNode* childNode) {
    childNode->parent = parentNode;
    childNode->nextSibling = nullptr;
    if (parentNode->firstChild == nullptr) {
        parentNode->firstChild = childNode;
        return;
    }
    CategoryNode* tail = parentNode->firstChild;
    while (tail->nextSibling != nullptr) {
        tail = tail->nextSibling;
    }
    tail->nextSibling = childNode;
}

// ============================================================================
// Constructor & Destructor
// ============================================================================

CategoryTree::CategoryTree()
    : root_(nullptr),
      categoryCount_(0),
      nextCategoryId_(1) {
    root_ = new CategoryNode(
        CategoryInfo(0, -1, "All Categories", "Root of auction category hierarchy"),
        nullptr);
}

CategoryTree::~CategoryTree() {
    destroySubtreeRecursive(root_);
    root_ = nullptr;
    categoryCount_ = 0;
}

// ============================================================================
// Private Recursive Helpers
//
// IMPORTANT LCRS INVARIANT:
//   In a First-Child / Next-Sibling tree, `node->nextSibling` is a SIBLING of
//   `node`, NOT part of `node`'s subtree. Every subtree-scoped recursion loops
//   across `node->firstChild` -> `child->nextSibling` so siblings of a target
//   subtree root are never mistakenly included or deleted.
// ============================================================================

CategoryNode* CategoryTree::findByIdRecursive(CategoryNode* node,
                                              int categoryId) const {
    if (node == nullptr) {
        return nullptr;
    }
    if (node->data.categoryId == categoryId) {
        return node;
    }

    for (CategoryNode* child = node->firstChild; child != nullptr; child = child->nextSibling) {
        CategoryNode* found = findByIdRecursive(child, categoryId);
        if (found != nullptr) {
            return found;
        }
    }
    return nullptr;
}

CategoryNode* CategoryTree::findByNameRecursive(CategoryNode* node,
                                                const string& name) const {
    if (node == nullptr) {
        return nullptr;
    }

    string targetLower = toLowerCase(name);
    if (node->data.categoryId != 0 && toLowerCase(node->data.name) == targetLower) {
        return node;
    }

    for (CategoryNode* child = node->firstChild; child != nullptr; child = child->nextSibling) {
        CategoryNode* found = findByNameRecursive(child, targetLower);
        if (found != nullptr) {
            return found;
        }
    }
    return nullptr;
}

void CategoryTree::formatTreeRecursive(const CategoryNode* node,
                                       int depth,
                                       string& outFormatted) const {
    if (node == nullptr) {
        return;
    }

    // Print non-root category with indentation proportional to its tree depth
    if (node->data.categoryId != 0) {
        for (int i = 0; i < depth; i++) {
            outFormatted += "    ";
        }
        outFormatted += "|-- [" + to_string(node->data.categoryId) + "] " + node->data.name;
        if (!node->data.description.empty()) {
            outFormatted += " (" + node->data.description + ")";
        }
        outFormatted += "\n";
    }

    int nextDepth = (node->data.categoryId == 0) ? 0 : (depth + 1);
    for (const CategoryNode* child = node->firstChild; child != nullptr; child = child->nextSibling) {
        formatTreeRecursive(child, nextDepth, outFormatted);
    }
}

void CategoryTree::collectSubtreeIdsRecursive(const CategoryNode* node,
                                              int* outIds,
                                              int& writeIndex,
                                              int maxCapacity) const {
    if (node == nullptr || writeIndex >= maxCapacity) {
        return;
    }

    if (node->data.categoryId > 0) {
        outIds[writeIndex++] = node->data.categoryId;
    }

    for (const CategoryNode* child = node->firstChild; child != nullptr; child = child->nextSibling) {
        collectSubtreeIdsRecursive(child, outIds, writeIndex, maxCapacity);
    }
}

void CategoryTree::exportPreOrderRecursive(const CategoryNode* node,
                                           CategoryInfo* outArray,
                                           int& writeIndex,
                                           int maxCapacity) const {
    if (node == nullptr || writeIndex >= maxCapacity) {
        return;
    }

    if (node->data.categoryId > 0) {
        outArray[writeIndex++] = node->data;
    }

    for (const CategoryNode* child = node->firstChild; child != nullptr; child = child->nextSibling) {
        exportPreOrderRecursive(child, outArray, writeIndex, maxCapacity);
    }
}

int CategoryTree::countSubtreeNodesRecursive(const CategoryNode* node) const {
    if (node == nullptr) {
        return 0;
    }

    int count = (node->data.categoryId > 0) ? 1 : 0;
    for (const CategoryNode* child = node->firstChild; child != nullptr; child = child->nextSibling) {
        count += countSubtreeNodesRecursive(child);
    }
    return count;
}

int CategoryTree::heightRecursive(const CategoryNode* node) const {
    if (node == nullptr) {
        return 0;
    }

    int maxChildHeight = 0;
    for (const CategoryNode* child = node->firstChild; child != nullptr; child = child->nextSibling) {
        int childH = heightRecursive(child);
        if (childH > maxChildHeight) {
            maxChildHeight = childH;
        }
    }

    // Virtual root (id == 0) does not add an extra visible level
    return (node->data.categoryId == 0) ? maxChildHeight : (1 + maxChildHeight);
}

void CategoryTree::destroySubtreeRecursive(CategoryNode* node) {
    if (node == nullptr) {
        return;
    }

    // Post-order cleanup: recursively free all children before deleting node
    CategoryNode* child = node->firstChild;
    while (child != nullptr) {
        CategoryNode* nextChild = child->nextSibling;
        destroySubtreeRecursive(child);
        child = nextChild;
    }
    delete node;
}

// ============================================================================
// Tree Mutation & Default Seeding
// ============================================================================

void CategoryTree::clear() {
    if (root_ != nullptr) {
        CategoryNode* child = root_->firstChild;
        while (child != nullptr) {
            CategoryNode* nextChild = child->nextSibling;
            destroySubtreeRecursive(child);
            child = nextChild;
        }
        root_->firstChild = nullptr;
    }
    categoryCount_ = 0;
    nextCategoryId_ = 1;
}

void CategoryTree::seedDefaultCategories() {
    clear();

    int electronicsId = addCategory(0, "Electronics", "Gadgets, computing, and consumer tech");
    addCategory(electronicsId, "Laptops & Computers", "Workstations, ultrabooks, and PCs");
    addCategory(electronicsId, "Smartphones", "Flagship and unlocked mobile devices");
    addCategory(electronicsId, "Cameras & Audio", "DSLR cameras, lenses, and headphones");

    int vehiclesId = addCategory(0, "Vehicles", "Cars, bikes, and automotive parts");
    addCategory(vehiclesId, "Cars", "Sedans, SUVs, and classic cars");
    addCategory(vehiclesId, "Motorcycles", "Sports bikes and cruisers");

    int collectiblesId = addCategory(0, "Collectibles & Art", "Rare coins, art, and antiques");
    addCategory(collectiblesId, "Rare Coins", "Historical and commemorative coins");
    addCategory(collectiblesId, "Fine Art", "Paintings, calligraphy, and sculptures");
    addCategory(collectiblesId, "Vintage Watches", "Mechanical and collector timepieces");

    int homeId = addCategory(0, "Home & Living", "Furniture and home appliances");
    addCategory(homeId, "Furniture", "Chairs, desks, and living room sets");
    addCategory(homeId, "Home Appliances", "Kitchen and smart home appliances");
}

int CategoryTree::addCategory(int parentCategoryId,
                              const string& name,
                              const string& description,
                              string* outError) {
    string cleanName = trimCategoryText(name);
    if (cleanName.empty()) {
        if (outError != nullptr) {
            *outError = "Category name cannot be empty.";
        }
        return -1;
    }

    if (parentCategoryId < 0) {
        parentCategoryId = 0;
    }

    CategoryNode* parentNode = findByIdRecursive(root_, parentCategoryId);
    if (parentNode == nullptr) {
        if (outError != nullptr) {
            *outError = "Parent category ID " + to_string(parentCategoryId) + " not found.";
        }
        return -1;
    }

    // Prevent duplicate sibling names under the same parent
    string cleanLower = toLowerCase(cleanName);
    for (CategoryNode* sibling = parentNode->firstChild; sibling != nullptr; sibling = sibling->nextSibling) {
        if (toLowerCase(sibling->data.name) == cleanLower) {
            if (outError != nullptr) {
                *outError = "Category '" + cleanName + "' already exists under '" + parentNode->data.name + "'.";
            }
            return -1;
        }
    }

    int assignedId = nextCategoryId_++;
    CategoryInfo info(assignedId, parentCategoryId, cleanName, trimCategoryText(description));
    CategoryNode* newNode = new CategoryNode(info, parentNode);
    attachChildNode(parentNode, newNode);
    categoryCount_++;

    return assignedId;
}

bool CategoryTree::insertLoadedCategory(const CategoryInfo& info) {
    if (info.categoryId <= 0 || trimCategoryText(info.name).empty()) {
        return false;
    }
    if (findByIdRecursive(root_, info.categoryId) != nullptr) {
        return false;
    }

    int parentId = (info.parentCategoryId < 0) ? 0 : info.parentCategoryId;
    CategoryNode* parentNode = findByIdRecursive(root_, parentId);
    if (parentNode == nullptr) {
        parentNode = root_;
        parentId = 0;
    }

    CategoryInfo normalizedInfo = info;
    normalizedInfo.parentCategoryId = parentId;
    CategoryNode* newNode = new CategoryNode(normalizedInfo, parentNode);
    attachChildNode(parentNode, newNode);
    categoryCount_++;

    if (info.categoryId >= nextCategoryId_) {
        nextCategoryId_ = info.categoryId + 1;
    }
    return true;
}

bool CategoryTree::removeCategorySubtree(int categoryId, string* outError) {
    if (categoryId <= 0) {
        if (outError != nullptr) {
            *outError = "Cannot remove the root category.";
        }
        return false;
    }

    CategoryNode* target = findByIdRecursive(root_, categoryId);
    if (target == nullptr || target->parent == nullptr) {
        if (outError != nullptr) {
            *outError = "Category ID " + to_string(categoryId) + " not found.";
        }
        return false;
    }

    // Unlink target from its parent's child chain
    CategoryNode* parent = target->parent;
    if (parent->firstChild == target) {
        parent->firstChild = target->nextSibling;
    } else {
        CategoryNode* prev = parent->firstChild;
        while (prev != nullptr && prev->nextSibling != target) {
            prev = prev->nextSibling;
        }
        if (prev != nullptr) {
            prev->nextSibling = target->nextSibling;
        }
    }
    target->nextSibling = nullptr;
    target->parent = nullptr;

    int removedCount = countSubtreeNodesRecursive(target);
    destroySubtreeRecursive(target);
    categoryCount_ -= removedCount;
    if (categoryCount_ < 0) {
        categoryCount_ = 0;
    }
    return true;
}

// ============================================================================
// Recursive Lookups, Formatting & Exports
// ============================================================================

const CategoryNode* CategoryTree::getRoot() const {
    return root_;
}

const CategoryNode* CategoryTree::findCategoryById(int categoryId) const {
    return findByIdRecursive(root_, categoryId);
}

const CategoryNode* CategoryTree::findCategoryByName(const string& name) const {
    if (trimCategoryText(name).empty()) {
        return nullptr;
    }
    return findByNameRecursive(root_, name);
}

bool CategoryTree::categoryExists(int categoryId) const {
    return (categoryId > 0 && findByIdRecursive(root_, categoryId) != nullptr);
}

string CategoryTree::getCategoryPath(int categoryId) const {
    const CategoryNode* current = findByIdRecursive(root_, categoryId);
    if (current == nullptr || current->data.categoryId == 0) {
        return "Uncategorized";
    }

    string path = current->data.name;
    current = current->parent;
    while (current != nullptr && current->data.categoryId != 0) {
        path = current->data.name + " > " + path;
        current = current->parent;
    }
    return path;
}

string CategoryTree::formatCategoryTree() const {
    if (categoryCount_ == 0) {
        return "(No categories defined)\n";
    }
    string formatted;
    formatTreeRecursive(root_, 0, formatted);
    return formatted;
}

int CategoryTree::getSubtreeCategoryIds(int categoryId, int*& outCategoryIds) const {
    const CategoryNode* target = findByIdRecursive(root_, categoryId);
    if (target == nullptr) {
        outCategoryIds = nullptr;
        return 0;
    }

    int total = countSubtreeNodesRecursive(target);
    if (total <= 0) {
        outCategoryIds = nullptr;
        return 0;
    }

    outCategoryIds = new int[total];
    int writeIdx = 0;
    collectSubtreeIdsRecursive(target, outCategoryIds, writeIdx, total);
    return writeIdx;
}

int CategoryTree::getCategoryCount() const {
    return categoryCount_;
}

int CategoryTree::getTreeHeight() const {
    return heightRecursive(root_);
}

int CategoryTree::getNextCategoryId() const {
    return nextCategoryId_;
}

int CategoryTree::exportAllCategories(CategoryInfo*& outCategories) const {
    if (categoryCount_ <= 0) {
        outCategories = nullptr;
        return 0;
    }

    outCategories = new CategoryInfo[categoryCount_];
    int writeIdx = 0;
    exportPreOrderRecursive(root_, outCategories, writeIdx, categoryCount_);
    return writeIdx;
}
