#ifndef CATEGORY_TREE_H
#define CATEGORY_TREE_H

#include "Models.h"
#include <string>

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

    CategoryNode* findByIdRec(CategoryNode* node, int categoryId) const;
    CategoryNode* findByNameRec(CategoryNode* node, const std::string& lowerName) const;
    void formatTreeRec(const CategoryNode* node, int depth, std::string& out) const;
    void collectIdsRec(const CategoryNode* node, int* outIds, int& idx) const;
    void exportPreOrderRec(const CategoryNode* node, CategoryInfo* outArr, int& idx) const;
    int countNodesRec(const CategoryNode* node) const;
    int heightRec(const CategoryNode* node) const;
    void destroySubtreeRec(CategoryNode* node);

public:
    CategoryTree();
    ~CategoryTree();

    void clear();
    void seedDefaultCategories();

    int addCategory(int parentCategoryId,
                    const std::string& name,
                    const std::string& description = "",
                    std::string* outError = nullptr);
    bool insertLoadedCategory(const CategoryInfo& info);
    bool removeCategorySubtree(int categoryId, std::string* outError = nullptr);

    const CategoryNode* findCategoryById(int categoryId) const;
    const CategoryNode* findCategoryByName(const std::string& name) const;
    std::string getCategoryPath(int categoryId) const;
    std::string formatCategoryTree() const;
    int getSubtreeCategoryIds(int categoryId, int*& outCategoryIds) const;

    int getCategoryCount() const { return categoryCount_; }
    int getTreeHeight() const { return heightRec(root_); }
    int exportAllCategories(CategoryInfo*& outCategories) const;
};

#endif
