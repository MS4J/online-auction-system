#ifndef CATEGORY_TREE_H
#define CATEGORY_TREE_H

#include "Models.h"
#include <string>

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

// General tree of categories using first-child and next-sibling pointers.
class CategoryTree {
private:
    CategoryNode* root_; // Virtual root (id = 0) holds all top-level categories.
    int categoryCount_;
    int nextCategoryId_;

    CategoryNode* findByIdRecursive(CategoryNode* node, int categoryId) const;
    CategoryNode* findByNameRecursive(CategoryNode* node, const std::string& name) const;
    void formatTreeRecursive(const CategoryNode* node,
                             int depth,
                             std::string& outFormatted) const;
    void collectSubtreeIdsRecursive(const CategoryNode* node,
                                    int* outIds,
                                    int& writeIndex,
                                    int maxCapacity) const;
    void exportPreOrderRecursive(const CategoryNode* node,
                                 CategoryInfo* outArray,
                                 int& writeIndex,
                                 int maxCapacity) const;
    int countSubtreeNodesRecursive(const CategoryNode* node) const;
    int heightRecursive(const CategoryNode* node) const;
    void destroySubtreeRecursive(CategoryNode* node);

public:
    CategoryTree();
    ~CategoryTree();

    CategoryTree(const CategoryTree&) = delete;
    CategoryTree& operator=(const CategoryTree&) = delete;

    void clear();
    void seedDefaultCategories();

    int addCategory(int parentCategoryId,
                    const std::string& name,
                    const std::string& description = "",
                    std::string* outError = nullptr);

    bool insertLoadedCategory(const CategoryInfo& info);
    bool removeCategorySubtree(int categoryId, std::string* outError = nullptr);

    const CategoryNode* getRoot() const;
    const CategoryNode* findCategoryById(int categoryId) const;
    const CategoryNode* findCategoryByName(const std::string& name) const;
    bool categoryExists(int categoryId) const;

    std::string getCategoryPath(int categoryId) const;
    std::string formatCategoryTree() const;

    // Collects categoryId and all subcategory IDs; caller must delete[] outCategoryIds.
    int getSubtreeCategoryIds(int categoryId, int*& outCategoryIds) const;

    int getCategoryCount() const;
    int getTreeHeight() const;
    int getNextCategoryId() const;

    int exportAllCategories(CategoryInfo*& outCategories) const;
};

#endif
