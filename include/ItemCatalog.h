#ifndef ITEM_CATALOG_H
#define ITEM_CATALOG_H

// ============================================================================
// File: include/ItemCatalog.h
// Project: Online Auction Management System (CS-222 DSA Semester Project)
// Features:
//   - Feature 2: Auction Item Listing Management
//   - Feature 5: Item Search, Filtering & Multi-Criteria Sorting
// DSA Concepts:
//   1. Custom Dynamic Resizing Array (AuctionItem* items_)
//   2. Custom Hash Map with Separate Chaining (itemId -> array index, O(1) avg)
//   3. Sorting Algorithms: Merge Sort O(n log n), Insertion Sort O(n^2),
//      Bubble Sort O(n^2)
//   4. Recursion: Recursive Merge Sort & Recursive Binary Search O(log n)
//   5. Classes with Nodes (ItemIndexNode)
// ============================================================================

#include "CategoryTree.h"
#include "Models.h"
#include <string>

// Criteria supported when sorting auction listings (Req 1.3 & Breakdown 5.2)
enum class ItemSortField {
    EFFECTIVE_PRICE     = 0, // Current highest bid if any, otherwise basePrice
    BASE_PRICE          = 1, // Starting basePrice
    CURRENT_HIGHEST_BID = 2, // Live highest bid amount
    REMAINING_TIME      = 3, // Seconds left until closingTime
    BID_COUNT           = 4, // Popularity by total bid count
    ITEM_ID             = 5  // Numeric itemId (also enables Binary Search)
};

// Explicit sorting algorithm selector (Demonstrates all 3 required sorts)
enum class SortAlgorithm {
    MERGE_SORT     = 0, // O(n log n) guaranteed, recursive divide-and-conquer
    INSERTION_SORT = 1, // O(n^2) worst, O(n) best on nearly sorted arrays
    BUBBLE_SORT    = 2  // O(n^2) with early-exit optimization
};

// Hash Map chain node mapping itemId -> contiguous index in items_[]
struct ItemIndexNode {
    int itemId;
    int arrayIndex;
    ItemIndexNode* next;

    ItemIndexNode(int id, int index)
        : itemId(id), arrayIndex(index), next(nullptr) {}
};

class ItemCatalog {
public:
    static const int DEFAULT_INITIAL_CAPACITY = 32;
    static const int DEFAULT_BUCKET_COUNT     = 101;

private:
    AuctionItem* items_;          // Dynamic resizing array of all auction listings
    int count_;                   // Current number of items stored
    int capacity_;                // Current allocated capacity of items_

    ItemIndexNode** idBuckets_;   // Separate-chaining Hash Map (itemId -> index)
    int bucketCount_;
    int nextItemId_;              // Auto-incrementing unique Item ID generator

    // --- Dynamic Array & Hash Index Helpers ---

    // Doubles dynamic array capacity and copies elements. Time Complexity: O(N)
    void resizeArray(int newCapacity);

    // Hash function for integer itemId. Time Complexity: O(1)
    int hashItemId(int itemId) const;

    // Inserts or updates (itemId -> arrayIndex) in hash map. Time: O(1) avg
    void putIndex(int itemId, int arrayIndex);

    // Removes itemId from hash map. Time: O(1) avg
    void removeIndex(int itemId);

    // Rebuilds entire hash index after structural removal. Time: O(N + B)
    void rebuildIndexTable();

    // Frees all ItemIndexNode chains without freeing bucket array. Time: O(N + B)
    void clearIndexTable();

    // --- Sorting & Searching Helpers ---

    // Comparator evaluating ordering of two items for the chosen field. Time: O(1)
    bool comesBefore(const AuctionItem& a,
                     const AuctionItem& b,
                     ItemSortField field,
                     bool ascending,
                     long long refNow) const;

    // Recursive divide-and-conquer Merge Sort helper. Time: O(n log n)
    void mergeSortRecursive(AuctionItem* arr,
                            AuctionItem* tempBuffer,
                            int left,
                            int right,
                            ItemSortField field,
                            bool ascending,
                            long long refNow) const;

    // Merges two sorted subarrays [left..mid] and [mid+1..right]. Time: O(n)
    void mergeHalves(AuctionItem* arr,
                     AuctionItem* tempBuffer,
                     int left,
                     int mid,
                     int right,
                     ItemSortField field,
                     bool ascending,
                     long long refNow) const;

    // Recursive Binary Search on an array sorted ascending by itemId. Time: O(log n)
    int binarySearchByIdRecursive(const AuctionItem* sortedByIdArr,
                                  int left,
                                  int right,
                                  int targetItemId) const;

    // Case-insensitive substring check for keyword search. Time: O(L1 * L2)
    bool containsCaseInsensitive(const std::string& haystack,
                                 const std::string& needle) const;

public:
    // Initializes dynamic array and ID Hash Map. Time Complexity: O(C + B)
    explicit ItemCatalog(int initialCapacity = DEFAULT_INITIAL_CAPACITY,
                         int bucketCount = DEFAULT_BUCKET_COUNT);

    // Frees dynamic array and hash table nodes. Time Complexity: O(N + B)
    ~ItemCatalog();

    // Prevent accidental shallow copying of raw heap pointers (Rule of Three)
    ItemCatalog(const ItemCatalog&) = delete;
    ItemCatalog& operator=(const ItemCatalog&) = delete;

    // Clears all items and resets index table. Time Complexity: O(N + B)
    void clear();

    // --- Seller Listing CRUD (Req 2.2 & Breakdown 2.2) ---

    // Creates a new auction listing and indexes it in O(1) amortized time.
    // Returns assigned itemId, or -1 on validation error.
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

    // Inserts an item loaded from data/items.txt preserving its itemId.
    // Time Complexity: O(1) amortized
    bool insertLoadedItem(const AuctionItem& item);

    // Updates an active listing owned by requestingSellerId.
    // Base price can only be edited before any bids are placed.
    // Time Complexity: O(1) average lookup
    bool updateListing(int itemId,
                       int requestingSellerId,
                       const std::string& newTitle,
                       const std::string& newDescription,
                       double newBasePrice,
                       long long additionalSeconds = 0,
                       std::string* outError = nullptr);

    // Cancels an active listing owned by requestingSellerId.
    // Time Complexity: O(1) average lookup
    bool cancelListing(int itemId,
                       int requestingSellerId,
                       std::string* outError = nullptr);

    // --- Live Bidding & Lifecycle State Synchronization ---

    // Updates item's live highest bid, leading bidder, and bid count.
    // Time Complexity: O(1) average
    bool updateHighestBidState(int itemId,
                               double highestBid,
                               int leadingBidderId,
                               const std::string& leadingBidderUsername,
                               int bidCount);

    // Marks an auction as CLOSED once finalized/expired. Time: O(1) avg
    bool markAuctionClosed(int itemId);

    // Marks or unmarks an item as featured for the ticker. Time: O(1) avg
    bool setFeatured(int itemId, bool featured);

    // --- Admin Moderation (Req 3.3) ---

    // Flags a suspicious/invalid listing for review. Time: O(1) avg
    bool flagListing(int itemId, std::string* outError = nullptr);

    // Approves a flagged listing back to ACTIVE status. Time: O(1) avg
    bool approveFlaggedListing(int itemId, std::string* outError = nullptr);

    // Permanently removes a listing from catalog array & hash map. Time: O(N)
    bool removeListingByAdmin(int itemId, std::string* outError = nullptr);

    // --- Searching & Filtering (Req 1.3 & Breakdown 5.1, 5.3) ---

    // Fast O(1) average lookup by itemId via custom Hash Map.
    AuctionItem* findById(int itemId);
    const AuctionItem* findById(int itemId) const;

    // Linear case-insensitive keyword search over title & description.
    // Allocates `outResults` (caller must `delete[] outResults`). Time: O(N)
    int searchByKeyword(const std::string& keyword,
                        AuctionItem*& outResults,
                        bool activeOnly = true) const;

    // Filters by category (including all recursive subcategories if categoryTree != nullptr
    // and categoryId > 0) and optional price range [minPrice, maxPrice] (use < 0 to ignore bound).
    // Allocates `outResults` (caller must `delete[] outResults`). Time: O(N)
    int filterItems(const CategoryTree* categoryTree,
                    int categoryId,
                    double minPrice,
                    double maxPrice,
                    bool activeOnly,
                    AuctionItem*& outResults) const;

    // Returns all listings created by a specific seller. Time: O(N)
    int getItemsBySeller(int sellerId, AuctionItem*& outResults) const;

    // Returns all FLAGGED listings for Admin moderation. Time: O(N)
    int getFlaggedItems(AuctionItem*& outResults) const;

    // Returns all currently ACTIVE listings. Time: O(N)
    int getActiveItems(AuctionItem*& outResults) const;

    // Returns ACTIVE listings whose closingTime <= nowTimestamp (for Closing Queue).
    // Time Complexity: O(N)
    int getExpiredActiveItems(long long nowTimestamp, AuctionItem*& outResults) const;

    // Recursive Binary Search on an array sorted ascending by itemId.
    // Returns index in sortedByIdArr, or -1 if not found. Time Complexity: O(log N)
    int binarySearchById(const AuctionItem* sortedByIdArr,
                         int n,
                         int targetItemId) const;

    // --- 3 Custom Sorting Algorithms (Breakdown 5.2) ---

    // Bubble Sort with early-exit flag. Time: O(n^2) worst, O(n) best
    void bubbleSort(AuctionItem* arr,
                    int n,
                    ItemSortField field,
                    bool ascending = true) const;

    // Insertion Sort. Time: O(n^2) worst, O(n) nearly sorted
    void insertionSort(AuctionItem* arr,
                       int n,
                       ItemSortField field,
                       bool ascending = true) const;

    // Recursive Merge Sort. Time: O(n log n) guaranteed, Space: O(n)
    void mergeSort(AuctionItem* arr,
                   int n,
                   ItemSortField field,
                   bool ascending = true) const;

    // Convenience dispatcher choosing MERGE_SORT, INSERTION_SORT, or BUBBLE_SORT.
    void sortItems(AuctionItem* arr,
                   int n,
                   SortAlgorithm algo,
                   ItemSortField field,
                   bool ascending = true) const;

    // --- Metadata & Persistence Exports ---

    // Returns total number of items currently in catalog. Time: O(1)
    int getItemCount() const;

    // Returns next auto-increment item ID. Time: O(1)
    int getNextItemId() const;

    // Exports a copy of all items into newly allocated array
    // (caller must `delete[] outItems`). Time Complexity: O(N)
    int exportAllItems(AuctionItem*& outItems) const;
};

#endif // ITEM_CATALOG_H
