#ifndef CATEGORY_TREE_H
#define CATEGORY_TREE_H

// ============================================================================
// File: include/CategoryTree.h
// Project: Online Auction Management System (CS-222 DSA Semester Project)
// Feature: Feature 2 — Auction Item Listing & Category Hierarchy
// DSA Concepts:
//   1. General N-ary Tree (First-Child / Next-Sibling pointer representation)
//   2. Recursion (search, traversal, subtree ID collection, height, cleanup)
//   3. Classes with Nodes (CategoryNode)
// ============================================================================

#include "Models.h"
#include <string>

// Tree Node representing a single category or subcategory in the hierarchy
struct CategoryNode {
    CategoryInfo data;
    CategoryNode* parent;
    CategoryNode* firstChild;
    CategoryNode* nextSibling;

    explicit CategoryNode(const CategoryInfo& info, CategoryNode* parentNode = nullptr)
        : data(info),
          parent(parentNode),
          firstChild(nullptr),
          nextSibling(nullptr) {}
};

class CategoryTree {
private:
    CategoryNode* root_;   // Virtual root node (categoryId = 0, "All Categories")
    int categoryCount_;    // Number of user-visible categories (excluding virtual root)
    int nextCategoryId_;   // Auto-incrementing Category ID generator

    // --- Recursive Internal Helpers (Satisfies Recursion Requirement) ---

    // Recursively searches subtree for matching categoryId. Time: O(N)
    CategoryNode* findByIdRecursive(CategoryNode* node, int categoryId) const;

    // Recursively searches subtree by case-insensitive name. Time: O(N)
    CategoryNode* findByNameRecursive(CategoryNode* node, const std::string& name) const;

    // Recursively formats indented hierarchy string (pre-order). Time: O(N)
    void formatTreeRecursive(const CategoryNode* node,
                             int depth,
                             std::string& outFormatted) const;

    // Recursively gathers categoryId + all descendant IDs into an array. Time: O(K)
    void collectSubtreeIdsRecursive(const CategoryNode* node,
                                    int* outIds,
                                    int& writeIndex,
                                    int maxCapacity) const;

    // Recursively exports categories in pre-order (parents before children)
    // so data/categories.txt always reloads cleanly. Time: O(N)
    void exportPreOrderRecursive(const CategoryNode* node,
                                 CategoryInfo* outArray,
                                 int& writeIndex,
                                 int maxCapacity) const;

    // Recursively counts nodes in a subtree. Time: O(K)
    int countSubtreeNodesRecursive(const CategoryNode* node) const;

    // Recursively computes height of subtree. Time: O(N)
    int heightRecursive(const CategoryNode* node) const;

    // Recursively frees all nodes in post-order (children before parent). Time: O(N)
    void destroySubtreeRecursive(CategoryNode* node);

public:
    // Initializes tree with virtual root (id = 0). Time Complexity: O(1)
    CategoryTree();

    // Recursively frees entire category tree. Time Complexity: O(N)
    ~CategoryTree();

    // Prevent accidental shallow copying of tree pointers (Rule of Three)
    CategoryTree(const CategoryTree&) = delete;
    CategoryTree& operator=(const CategoryTree&) = delete;

    // Deletes all categories under root and resets counters. Time Complexity: O(N)
    void clear();

    // Populates default auction categories (Electronics, Vehicles, Collectibles, etc.).
    // Time Complexity: O(N)
    void seedDefaultCategories();

    // Adds a new category/subcategory under parentCategoryId (0 = top-level).
    // Returns newly created categoryId, or -1 on error. Time Complexity: O(N)
    int addCategory(int parentCategoryId,
                    const std::string& name,
                    const std::string& description = "",
                    std::string* outError = nullptr);

    // Inserts a category loaded from data/categories.txt preserving its ID.
    // Time Complexity: O(N)
    bool insertLoadedCategory(const CategoryInfo& info);

    // Removes a category and its entire descendant subtree. Time Complexity: O(N)
    bool removeCategorySubtree(int categoryId, std::string* outError = nullptr);

    // --- Recursive Lookups & Queries ---

    // Returns pointer to virtual root node. Time Complexity: O(1)
    const CategoryNode* getRoot() const;

    // Recursive search by category ID. Time Complexity: O(N)
    const CategoryNode* findCategoryById(int categoryId) const;

    // Recursive search by category name (case-insensitive). Time Complexity: O(N)
    const CategoryNode* findCategoryByName(const std::string& name) const;

    // Checks if a category ID exists in the tree. Time Complexity: O(N)
    bool categoryExists(int categoryId) const;

    // Walks parent pointers to build breadcrumb path e.g. "Electronics > Laptops".
    // Time Complexity: O(H), H = tree height
    std::string getCategoryPath(int categoryId) const;

    // Returns indented tree visualization via recursive pre-order traversal (Breakdown 2.3).
    // Time Complexity: O(N)
    std::string formatCategoryTree() const;

    // Allocates `outCategoryIds` with categoryId and all recursive descendant IDs
    // (caller must `delete[] outCategoryIds`). Enables hierarchical filtering!
    // Returns count of IDs collected. Time Complexity: O(N)
    int getSubtreeCategoryIds(int categoryId, int*& outCategoryIds) const;

    // --- Metadata & Persistence Export ---

    // Returns total number of categories (excluding virtual root). Time: O(1)
    int getCategoryCount() const;

    // Returns height of the category hierarchy via recursion. Time: O(N)
    int getTreeHeight() const;

    // Returns next auto-increment category ID. Time: O(1)
    int getNextCategoryId() const;

    // Exports all categories in pre-order into newly allocated array
    // (caller must `delete[] outCategories`). Time Complexity: O(N)
    int exportAllCategories(CategoryInfo*& outCategories) const;
};

#endif // CATEGORY_TREE_H
