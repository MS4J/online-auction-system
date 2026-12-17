#ifndef ITEM_CATALOG_H
#define ITEM_CATALOG_H

#include "CategoryTree.h"
#include "Models.h"
#include <string>

enum class ItemSortField {
    EFFECTIVE_PRICE = 0,
    BASE_PRICE = 1,
    CURRENT_HIGHEST_BID = 2,
    REMAINING_TIME = 3,
    BID_COUNT = 4,
    ITEM_ID = 5
};

enum class SortAlgorithm { MERGE_SORT = 0, INSERTION_SORT = 1, BUBBLE_SORT = 2 };

struct ItemIndexNode {
    int itemId;
    int arrayIndex;
    ItemIndexNode* next;

    ItemIndexNode(int id, int idx) : itemId(id), arrayIndex(idx), next(nullptr) {}
};

// Dynamic array of items + Hash Map index for O(1) lookup by item ID.
class ItemCatalog {
private:
    static const int BUCKET_COUNT = 101;
    AuctionItem* items_;
    int count_;
    int capacity_;
    ItemIndexNode* idBuckets_[BUCKET_COUNT];
    int nextItemId_;

    void resizeArray(int newCapacity);
    int hashItemId(int itemId) const;
    void putIndex(int itemId, int arrayIndex);
    void rebuildIndexTable();
    void clearIndexTable();

    bool comesBefore(const AuctionItem& a, const AuctionItem& b,
                     ItemSortField field, bool ascending, long long refNow) const;
    void mergeSortRec(AuctionItem* arr, AuctionItem* temp, int left, int right,
                      ItemSortField field, bool ascending, long long refNow) const;
    void mergeHalves(AuctionItem* arr, AuctionItem* temp, int left, int mid, int right,
                     ItemSortField field, bool ascending, long long refNow) const;
    int binarySearchRec(const AuctionItem* arr, int left, int right, int targetItemId) const;

public:
    ItemCatalog();
    ~ItemCatalog();

    void clear();
    int createListing(const std::string& title,
                      const std::string& description,
                      int categoryId,
                      const std::string& categoryName,
                      int sellerId,
                      const std::string& sellerUsername,
                      double basePrice,
                      long long durationSeconds,
                      bool isFeatured = false,
                      std::string* outError = nullptr);
    bool insertLoadedItem(const AuctionItem& item);
    bool updateListing(int itemId, int requestingSellerId, const std::string& newTitle,
                       const std::string& newDescription, double newBasePrice,
                       long long additionalSeconds = 0, std::string* outError = nullptr);
    bool cancelListing(int itemId, int requestingSellerId, std::string* outError = nullptr);

    bool markAuctionClosed(int itemId);
    bool flagListing(int itemId, std::string* outError = nullptr);
    bool approveFlaggedListing(int itemId, std::string* outError = nullptr);
    bool removeListingByAdmin(int itemId, std::string* outError = nullptr);

    AuctionItem* findById(int itemId) const;

    int searchByKeyword(const std::string& keyword, AuctionItem*& outResults, bool activeOnly = true) const;
    int filterItems(const CategoryTree* tree, int categoryId, double minPrice, double maxPrice,
                    bool activeOnly, AuctionItem*& outResults) const;
    int getItemsBySeller(int sellerId, AuctionItem*& outResults) const;
    int getActiveItems(AuctionItem*& outResults) const;
    int getExpiredActiveItems(long long nowTimestamp, AuctionItem*& outResults) const;

    int binarySearchById(const AuctionItem* sortedArr, int n, int targetItemId) const;
    void bubbleSort(AuctionItem* arr, int n, ItemSortField field, bool ascending = true) const;
    void insertionSort(AuctionItem* arr, int n, ItemSortField field, bool ascending = true) const;
    void mergeSort(AuctionItem* arr, int n, ItemSortField field, bool ascending = true) const;
    void sortItems(AuctionItem* arr, int n, SortAlgorithm algo, ItemSortField field, bool ascending = true) const;

    int getItemCount() const { return count_; }
    int exportAllItems(AuctionItem*& outItems) const;
};

#endif
