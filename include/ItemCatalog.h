#ifndef ITEM_CATALOG_H
#define ITEM_CATALOG_H

#include "CategoryTree.h"
#include "Models.h"
#include <string>

enum class ItemSortField {
    EFFECTIVE_PRICE     = 0,
    BASE_PRICE          = 1,
    CURRENT_HIGHEST_BID = 2,
    REMAINING_TIME      = 3,
    BID_COUNT           = 4,
    ITEM_ID             = 5
};

enum class SortAlgorithm {
    MERGE_SORT     = 0,
    INSERTION_SORT = 1,
    BUBBLE_SORT    = 2
};

struct ItemIndexNode {
    int itemId;
    int arrayIndex;
    ItemIndexNode* next;

    ItemIndexNode(int id, int index)
        : itemId(id), arrayIndex(index), next(nullptr) {}
};

// Stores auction items in a dynamic array with a hash map for fast ID lookup.
class ItemCatalog {
public:
    static const int DEFAULT_INITIAL_CAPACITY = 32;
    static const int DEFAULT_BUCKET_COUNT     = 101;

private:
    AuctionItem* items_;
    int count_;
    int capacity_;

    ItemIndexNode** idBuckets_;
    int bucketCount_;
    int nextItemId_;

    void resizeArray(int newCapacity);
    int hashItemId(int itemId) const;
    void putIndex(int itemId, int arrayIndex);
    void removeIndex(int itemId);
    void rebuildIndexTable();
    void clearIndexTable();

    bool comesBefore(const AuctionItem& a,
                     const AuctionItem& b,
                     ItemSortField field,
                     bool ascending,
                     long long refNow) const;

    void mergeSortRecursive(AuctionItem* arr,
                            AuctionItem* tempBuffer,
                            int left,
                            int right,
                            ItemSortField field,
                            bool ascending,
                            long long refNow) const;

    void mergeHalves(AuctionItem* arr,
                     AuctionItem* tempBuffer,
                     int left,
                     int mid,
                     int right,
                     ItemSortField field,
                     bool ascending,
                     long long refNow) const;

    int binarySearchByIdRecursive(const AuctionItem* sortedByIdArr,
                                  int left,
                                  int right,
                                  int targetItemId) const;

    bool containsCaseInsensitive(const std::string& haystack,
                                 const std::string& needle) const;

public:
    explicit ItemCatalog(int initialCapacity = DEFAULT_INITIAL_CAPACITY,
                         int bucketCount = DEFAULT_BUCKET_COUNT);
    ~ItemCatalog();

    ItemCatalog(const ItemCatalog&) = delete;
    ItemCatalog& operator=(const ItemCatalog&) = delete;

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

    bool updateListing(int itemId,
                       int requestingSellerId,
                       const std::string& newTitle,
                       const std::string& newDescription,
                       double newBasePrice,
                       long long additionalSeconds = 0,
                       std::string* outError = nullptr);

    bool cancelListing(int itemId,
                       int requestingSellerId,
                       std::string* outError = nullptr);

    bool updateHighestBidState(int itemId,
                               double highestBid,
                               int leadingBidderId,
                               const std::string& leadingBidderUsername,
                               int bidCount);

    bool markAuctionClosed(int itemId);
    bool setFeatured(int itemId, bool featured);

    bool flagListing(int itemId, std::string* outError = nullptr);
    bool approveFlaggedListing(int itemId, std::string* outError = nullptr);
    bool removeListingByAdmin(int itemId, std::string* outError = nullptr);

    AuctionItem* findById(int itemId);
    const AuctionItem* findById(int itemId) const;

    // Search, filter, and export functions allocate output arrays that the caller must delete[].
    int searchByKeyword(const std::string& keyword,
                        AuctionItem*& outResults,
                        bool activeOnly = true) const;

    // Includes subcategories if categoryTree is provided; use negative prices to skip bounds.
    int filterItems(const CategoryTree* categoryTree,
                    int categoryId,
                    double minPrice,
                    double maxPrice,
                    bool activeOnly,
                    AuctionItem*& outResults) const;

    int getItemsBySeller(int sellerId, AuctionItem*& outResults) const;
    int getFlaggedItems(AuctionItem*& outResults) const;
    int getActiveItems(AuctionItem*& outResults) const;
    int getExpiredActiveItems(long long nowTimestamp, AuctionItem*& outResults) const;

    int binarySearchById(const AuctionItem* sortedByIdArr,
                         int n,
                         int targetItemId) const;

    void bubbleSort(AuctionItem* arr,
                    int n,
                    ItemSortField field,
                    bool ascending = true) const;

    void insertionSort(AuctionItem* arr,
                       int n,
                       ItemSortField field,
                       bool ascending = true) const;

    void mergeSort(AuctionItem* arr,
                   int n,
                   ItemSortField field,
                   bool ascending = true) const;

    void sortItems(AuctionItem* arr,
                   int n,
                   SortAlgorithm algo,
                   ItemSortField field,
                   bool ascending = true) const;

    int getItemCount() const;
    int getNextItemId() const;
    int exportAllItems(AuctionItem*& outItems) const;
};

#endif
