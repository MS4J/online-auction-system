// ============================================================================
// File: src/ItemCatalog.cpp
// Project: Online Auction Management System (CS-222 DSA Semester Project)
// Features:
//   - Feature 2: Auction Item Listing Management
//   - Feature 5: Item Search, Filtering & Multi-Criteria Sorting
// DSA Concepts:
//   - Custom Dynamic Resizing Array (AuctionItem* items_)
//   - Custom Separate-Chaining Hash Map (itemId -> arrayIndex, O(1) avg)
//   - Custom Sorting: Merge Sort O(n log n), Insertion Sort O(n^2),
//     Bubble Sort O(n^2) with early-exit optimization
//   - Recursion: Recursive Merge Sort & Recursive Binary Search O(log n)
// ============================================================================

#include "ItemCatalog.h"
#include <cctype>

using namespace std;

// Helper to trim leading and trailing spaces
static string trimItemText(const string& text) {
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

// Returns current highest bid if item has bids, otherwise starting basePrice
static double computeEffectivePrice(const AuctionItem& item) {
    if (item.bidCount > 0 && item.currentHighestBid >= item.basePrice) {
        return item.currentHighestBid;
    }
    return item.basePrice;
}

// Linear check whether target exists in an int array
static bool intArrayContains(const int* arr, int count, int target) {
    for (int i = 0; i < count; i++) {
        if (arr[i] == target) {
            return true;
        }
    }
    return false;
}

// ============================================================================
// Constructor & Destructor
// ============================================================================

ItemCatalog::ItemCatalog(int initialCapacity, int bucketCount)
    : items_(nullptr),
      count_(0),
      capacity_(initialCapacity > 0 ? initialCapacity : DEFAULT_INITIAL_CAPACITY),
      idBuckets_(nullptr),
      bucketCount_(bucketCount > 0 ? bucketCount : DEFAULT_BUCKET_COUNT),
      nextItemId_(1) {
    items_ = new AuctionItem[capacity_];
    idBuckets_ = new ItemIndexNode*[bucketCount_];
    for (int i = 0; i < bucketCount_; i++) {
        idBuckets_[i] = nullptr;
    }
}

ItemCatalog::~ItemCatalog() {
    clearIndexTable();
    delete[] idBuckets_;
    idBuckets_ = nullptr;

    delete[] items_;
    items_ = nullptr;
    count_ = 0;
    capacity_ = 0;
}

// ============================================================================
// Private Dynamic Array & Hash Map Helpers
// ============================================================================

void ItemCatalog::resizeArray(int newCapacity) {
    if (newCapacity <= capacity_) {
        return;
    }
    AuctionItem* newBuffer = new AuctionItem[newCapacity];
    for (int i = 0; i < count_; i++) {
        newBuffer[i] = items_[i];
    }
    delete[] items_;
    items_ = newBuffer;
    capacity_ = newCapacity;
}

int ItemCatalog::hashItemId(int itemId) const {
    int mod = itemId % bucketCount_;
    return (mod < 0) ? (mod + bucketCount_) : mod;
}

void ItemCatalog::putIndex(int itemId, int arrayIndex) {
    int bucketIdx = hashItemId(itemId);
    ItemIndexNode* current = idBuckets_[bucketIdx];
    while (current != nullptr) {
        if (current->itemId == itemId) {
            current->arrayIndex = arrayIndex;
            return;
        }
        current = current->next;
    }

    ItemIndexNode* node = new ItemIndexNode(itemId, arrayIndex);
    node->next = idBuckets_[bucketIdx];
    idBuckets_[bucketIdx] = node;
}

void ItemCatalog::removeIndex(int itemId) {
    int bucketIdx = hashItemId(itemId);
    ItemIndexNode* prev = nullptr;
    ItemIndexNode* current = idBuckets_[bucketIdx];

    while (current != nullptr) {
        if (current->itemId == itemId) {
            if (prev == nullptr) {
                idBuckets_[bucketIdx] = current->next;
            } else {
                prev->next = current->next;
            }
            delete current;
            return;
        }
        prev = current;
        current = current->next;
    }
}

void ItemCatalog::clearIndexTable() {
    if (idBuckets_ == nullptr) {
        return;
    }
    for (int i = 0; i < bucketCount_; i++) {
        ItemIndexNode* current = idBuckets_[i];
        while (current != nullptr) {
            ItemIndexNode* nextNode = current->next;
            delete current;
            current = nextNode;
        }
        idBuckets_[i] = nullptr;
    }
}

void ItemCatalog::rebuildIndexTable() {
    clearIndexTable();
    for (int i = 0; i < count_; i++) {
        putIndex(items_[i].itemId, i);
    }
}

// ============================================================================
// Private Sorting & Searching Helpers
// ============================================================================

bool ItemCatalog::comesBefore(const AuctionItem& a,
                              const AuctionItem& b,
                              ItemSortField field,
                              bool ascending,
                              long long refNow) const {
    int cmp = 0;

    switch (field) {
        case ItemSortField::EFFECTIVE_PRICE: {
            double pa = computeEffectivePrice(a);
            double pb = computeEffectivePrice(b);
            cmp = (pa < pb) ? -1 : ((pa > pb) ? 1 : 0);
            break;
        }
        case ItemSortField::BASE_PRICE: {
            cmp = (a.basePrice < b.basePrice) ? -1 : ((a.basePrice > b.basePrice) ? 1 : 0);
            break;
        }
        case ItemSortField::CURRENT_HIGHEST_BID: {
            cmp = (a.currentHighestBid < b.currentHighestBid)
                      ? -1
                      : ((a.currentHighestBid > b.currentHighestBid) ? 1 : 0);
            break;
        }
        case ItemSortField::REMAINING_TIME: {
            long long ra = a.getRemainingSeconds(refNow);
            long long rb = b.getRemainingSeconds(refNow);
            cmp = (ra < rb) ? -1 : ((ra > rb) ? 1 : 0);
            break;
        }
        case ItemSortField::BID_COUNT: {
            cmp = (a.bidCount < b.bidCount) ? -1 : ((a.bidCount > b.bidCount) ? 1 : 0);
            break;
        }
        case ItemSortField::ITEM_ID: {
            cmp = (a.itemId < b.itemId) ? -1 : ((a.itemId > b.itemId) ? 1 : 0);
            break;
        }
    }

    if (cmp == 0) {
        return a.itemId < b.itemId;
    }
    return ascending ? (cmp < 0) : (cmp > 0);
}

void ItemCatalog::mergeHalves(AuctionItem* arr,
                              AuctionItem* tempBuffer,
                              int left,
                              int mid,
                              int right,
                              ItemSortField field,
                              bool ascending,
                              long long refNow) const {
    int i = left;
    int j = mid + 1;
    int k = left;

    while (i <= mid && j <= right) {
        if (!comesBefore(arr[j], arr[i], field, ascending, refNow)) {
            tempBuffer[k++] = arr[i++];
        } else {
            tempBuffer[k++] = arr[j++];
        }
    }

    while (i <= mid) {
        tempBuffer[k++] = arr[i++];
    }
    while (j <= right) {
        tempBuffer[k++] = arr[j++];
    }

    for (int idx = left; idx <= right; idx++) {
        arr[idx] = tempBuffer[idx];
    }
}

void ItemCatalog::mergeSortRecursive(AuctionItem* arr,
                                     AuctionItem* tempBuffer,
                                     int left,
                                     int right,
                                     ItemSortField field,
                                     bool ascending,
                                     long long refNow) const {
    if (left >= right) {
        return;
    }

    int mid = left + (right - left) / 2;
    mergeSortRecursive(arr, tempBuffer, left, mid, field, ascending, refNow);
    mergeSortRecursive(arr, tempBuffer, mid + 1, right, field, ascending, refNow);
    mergeHalves(arr, tempBuffer, left, mid, right, field, ascending, refNow);
}

int ItemCatalog::binarySearchByIdRecursive(const AuctionItem* sortedByIdArr,
                                           int left,
                                           int right,
                                           int targetItemId) const {
    if (left > right) {
        return -1;
    }

    int mid = left + (right - left) / 2;
    if (sortedByIdArr[mid].itemId == targetItemId) {
        return mid;
    }
    if (targetItemId < sortedByIdArr[mid].itemId) {
        return binarySearchByIdRecursive(sortedByIdArr, left, mid - 1, targetItemId);
    }
    return binarySearchByIdRecursive(sortedByIdArr, mid + 1, right, targetItemId);
}

bool ItemCatalog::containsCaseInsensitive(const string& haystack,
                                          const string& needle) const {
    if (needle.empty()) {
        return true;
    }
    if (needle.length() > haystack.length()) {
        return false;
    }

    size_t maxStart = haystack.length() - needle.length();
    for (size_t i = 0; i <= maxStart; i++) {
        bool matched = true;
        for (size_t j = 0; j < needle.length(); j++) {
            char hc = (char)tolower((unsigned char)haystack[i + j]);
            char nc = (char)tolower((unsigned char)needle[j]);
            if (hc != nc) {
                matched = false;
                break;
            }
        }
        if (matched) {
            return true;
        }
    }
    return false;
}

// ============================================================================
// Lifecycle & Seller CRUD
// ============================================================================

void ItemCatalog::clear() {
    clearIndexTable();
    count_ = 0;
    nextItemId_ = 1;
}

int ItemCatalog::createListing(const string& title,
                               const string& description,
                               int categoryId,
                               const string& categoryName,
                               int sellerId,
                               const string& sellerUsername,
                               double basePrice,
                               long long durationSeconds,
                               bool isFeatured,
                               string* outError) {
    string cleanTitle = trimItemText(title);
    string cleanDesc = trimItemText(description);

    if (cleanTitle.empty()) {
        if (outError != nullptr) {
            *outError = "Item title cannot be empty.";
        }
        return -1;
    }
    if (sellerId <= 0) {
        if (outError != nullptr) {
            *outError = "Invalid seller ID.";
        }
        return -1;
    }
    if (basePrice <= 0.0) {
        if (outError != nullptr) {
            *outError = "Base price must be greater than zero.";
        }
        return -1;
    }
    if (durationSeconds <= 0) {
        if (outError != nullptr) {
            *outError = "Auction duration must be positive.";
        }
        return -1;
    }

    if (count_ >= capacity_) {
        resizeArray(capacity_ * 2);
    }

    long long nowTs = getCurrentTimestamp();
    int assignedId = nextItemId_++;

    AuctionItem newItem(assignedId,
                        cleanTitle,
                        cleanDesc,
                        categoryId,
                        categoryName,
                        sellerId,
                        sellerUsername,
                        basePrice,
                        nowTs,
                        nowTs + durationSeconds,
                        AuctionStatus::ACTIVE,
                        isFeatured);

    items_[count_] = newItem;
    putIndex(assignedId, count_);
    count_++;
    return assignedId;
}

bool ItemCatalog::insertLoadedItem(const AuctionItem& item) {
    if (item.itemId <= 0 || findById(item.itemId) != nullptr) {
        return false;
    }
    if (count_ >= capacity_) {
        resizeArray(capacity_ * 2);
    }

    items_[count_] = item;
    putIndex(item.itemId, count_);
    count_++;

    if (item.itemId >= nextItemId_) {
        nextItemId_ = item.itemId + 1;
    }
    return true;
}

bool ItemCatalog::updateListing(int itemId,
                                int requestingSellerId,
                                const string& newTitle,
                                const string& newDescription,
                                double newBasePrice,
                                long long additionalSeconds,
                                string* outError) {
    AuctionItem* item = findById(itemId);
    if (item == nullptr) {
        if (outError != nullptr) {
            *outError = "Auction item not found.";
        }
        return false;
    }
    if (item->sellerId != requestingSellerId) {
        if (outError != nullptr) {
            *outError = "Permission denied: you do not own this listing.";
        }
        return false;
    }
    if (item->status != AuctionStatus::ACTIVE) {
        if (outError != nullptr) {
            *outError = "Only ACTIVE listings can be updated.";
        }
        return false;
    }

    string cleanTitle = trimItemText(newTitle);
    if (!cleanTitle.empty()) {
        item->title = cleanTitle;
    }
    string cleanDesc = trimItemText(newDescription);
    if (!cleanDesc.empty()) {
        item->description = cleanDesc;
    }

    if (newBasePrice > 0.0 && newBasePrice != item->basePrice) {
        if (item->bidCount > 0) {
            if (outError != nullptr) {
                *outError = "Cannot change base price after bids have already been placed.";
            }
            return false;
        }
        item->basePrice = newBasePrice;
    }

    if (additionalSeconds > 0) {
        item->closingTime += additionalSeconds;
    }
    return true;
}

bool ItemCatalog::cancelListing(int itemId,
                                int requestingSellerId,
                                string* outError) {
    AuctionItem* item = findById(itemId);
    if (item == nullptr) {
        if (outError != nullptr) {
            *outError = "Auction item not found.";
        }
        return false;
    }
    if (item->sellerId != requestingSellerId) {
        if (outError != nullptr) {
            *outError = "Permission denied: you can only cancel your own listings.";
        }
        return false;
    }
    if (item->status != AuctionStatus::ACTIVE) {
        if (outError != nullptr) {
            *outError = "Only ACTIVE listings can be cancelled.";
        }
        return false;
    }
    if (item->bidCount > 0) {
        if (outError != nullptr) {
            *outError = "Cannot cancel an auction that already has active bids.";
        }
        return false;
    }

    item->status = AuctionStatus::CANCELLED;
    item->isFeatured = false;
    return true;
}

// ============================================================================
// Live Bidding & Lifecycle State Synchronization
// ============================================================================

bool ItemCatalog::updateHighestBidState(int itemId,
                                        double highestBid,
                                        int leadingBidderId,
                                        const string& leadingBidderUsername,
                                        int bidCount) {
    AuctionItem* item = findById(itemId);
    if (item == nullptr) {
        return false;
    }
    item->currentHighestBid = highestBid;
    item->leadingBidderId = leadingBidderId;
    item->leadingBidderUsername = leadingBidderUsername.empty() ? "None" : leadingBidderUsername;
    item->bidCount = (bidCount >= 0) ? bidCount : 0;
    return true;
}

bool ItemCatalog::markAuctionClosed(int itemId) {
    AuctionItem* item = findById(itemId);
    if (item == nullptr) {
        return false;
    }
    item->status = AuctionStatus::CLOSED;
    item->isFeatured = false;
    return true;
}

bool ItemCatalog::setFeatured(int itemId, bool featured) {
    AuctionItem* item = findById(itemId);
    if (item == nullptr) {
        return false;
    }
    item->isFeatured = featured;
    return true;
}

// ============================================================================
// Admin Moderation
// ============================================================================

bool ItemCatalog::flagListing(int itemId, string* outError) {
    AuctionItem* item = findById(itemId);
    if (item == nullptr) {
        if (outError != nullptr) {
            *outError = "Auction item not found.";
        }
        return false;
    }
    if (item->status == AuctionStatus::CLOSED || item->status == AuctionStatus::CANCELLED) {
        if (outError != nullptr) {
            *outError = "Cannot flag a closed or cancelled listing.";
        }
        return false;
    }
    item->status = AuctionStatus::FLAGGED;
    item->isFeatured = false;
    return true;
}

bool ItemCatalog::approveFlaggedListing(int itemId, string* outError) {
    AuctionItem* item = findById(itemId);
    if (item == nullptr) {
        if (outError != nullptr) {
            *outError = "Auction item not found.";
        }
        return false;
    }
    if (item->status != AuctionStatus::FLAGGED) {
        if (outError != nullptr) {
            *outError = "Listing is not currently flagged.";
        }
        return false;
    }
    item->status = AuctionStatus::ACTIVE;
    return true;
}

bool ItemCatalog::removeListingByAdmin(int itemId, string* outError) {
    int bucketIdx = hashItemId(itemId);
    int foundIdx = -1;
    ItemIndexNode* current = idBuckets_[bucketIdx];
    while (current != nullptr) {
        if (current->itemId == itemId) {
            foundIdx = current->arrayIndex;
            break;
        }
        current = current->next;
    }

    if (foundIdx < 0 || foundIdx >= count_) {
        if (outError != nullptr) {
            *outError = "Auction item ID not found.";
        }
        return false;
    }

    // Shift subsequent elements left to keep dynamic array contiguous
    for (int i = foundIdx; i < count_ - 1; i++) {
        items_[i] = items_[i + 1];
    }
    count_--;

    // Rebuild hash index so shifted array positions stay accurate
    rebuildIndexTable();
    return true;
}

// ============================================================================
// Fast Lookup, Search & Filtering
// ============================================================================

AuctionItem* ItemCatalog::findById(int itemId) {
    if (itemId <= 0) {
        return nullptr;
    }
    int bucketIdx = hashItemId(itemId);
    ItemIndexNode* current = idBuckets_[bucketIdx];
    while (current != nullptr) {
        if (current->itemId == itemId) {
            return &items_[current->arrayIndex];
        }
        current = current->next;
    }
    return nullptr;
}

const AuctionItem* ItemCatalog::findById(int itemId) const {
    if (itemId <= 0) {
        return nullptr;
    }
    int bucketIdx = hashItemId(itemId);
    const ItemIndexNode* current = idBuckets_[bucketIdx];
    while (current != nullptr) {
        if (current->itemId == itemId) {
            return &items_[current->arrayIndex];
        }
        current = current->next;
    }
    return nullptr;
}

int ItemCatalog::searchByKeyword(const string& keyword,
                                 AuctionItem*& outResults,
                                 bool activeOnly) const {
    string cleanKeyword = trimItemText(keyword);

    int matchCount = 0;
    for (int i = 0; i < count_; i++) {
        if (activeOnly && items_[i].status != AuctionStatus::ACTIVE) {
            continue;
        }
        if (cleanKeyword.empty() ||
            containsCaseInsensitive(items_[i].title, cleanKeyword) ||
            containsCaseInsensitive(items_[i].description, cleanKeyword) ||
            containsCaseInsensitive(items_[i].categoryName, cleanKeyword)) {
            matchCount++;
        }
    }

    if (matchCount == 0) {
        outResults = nullptr;
        return 0;
    }

    outResults = new AuctionItem[matchCount];
    int writeIdx = 0;
    for (int i = 0; i < count_; i++) {
        if (activeOnly && items_[i].status != AuctionStatus::ACTIVE) {
            continue;
        }
        if (cleanKeyword.empty() ||
            containsCaseInsensitive(items_[i].title, cleanKeyword) ||
            containsCaseInsensitive(items_[i].description, cleanKeyword) ||
            containsCaseInsensitive(items_[i].categoryName, cleanKeyword)) {
            outResults[writeIdx++] = items_[i];
        }
    }
    return writeIdx;
}

int ItemCatalog::filterItems(const CategoryTree* categoryTree,
                             int categoryId,
                             double minPrice,
                             double maxPrice,
                             bool activeOnly,
                             AuctionItem*& outResults) const {
    int* allowedCategoryIds = nullptr;
    int allowedCategoryCount = 0;

    if (categoryId > 0) {
        if (categoryTree != nullptr) {
            allowedCategoryCount =
                categoryTree->getSubtreeCategoryIds(categoryId, allowedCategoryIds);
            if (allowedCategoryCount == 0) {
                outResults = nullptr;
                return 0;
            }
        } else {
            allowedCategoryIds = new int[1];
            allowedCategoryIds[0] = categoryId;
            allowedCategoryCount = 1;
        }
    }

    int matchCount = 0;
    for (int i = 0; i < count_; i++) {
        if (activeOnly && items_[i].status != AuctionStatus::ACTIVE) {
            continue;
        }
        if (categoryId > 0 &&
            !intArrayContains(allowedCategoryIds, allowedCategoryCount, items_[i].categoryId)) {
            continue;
        }
        double effectivePrice = computeEffectivePrice(items_[i]);
        if (minPrice >= 0.0 && effectivePrice < minPrice) {
            continue;
        }
        if (maxPrice >= 0.0 && effectivePrice > maxPrice) {
            continue;
        }
        matchCount++;
    }

    if (matchCount == 0) {
        delete[] allowedCategoryIds;
        outResults = nullptr;
        return 0;
    }

    outResults = new AuctionItem[matchCount];
    int writeIdx = 0;
    for (int i = 0; i < count_; i++) {
        if (activeOnly && items_[i].status != AuctionStatus::ACTIVE) {
            continue;
        }
        if (categoryId > 0 &&
            !intArrayContains(allowedCategoryIds, allowedCategoryCount, items_[i].categoryId)) {
            continue;
        }
        double effectivePrice = computeEffectivePrice(items_[i]);
        if (minPrice >= 0.0 && effectivePrice < minPrice) {
            continue;
        }
        if (maxPrice >= 0.0 && effectivePrice > maxPrice) {
            continue;
        }
        outResults[writeIdx++] = items_[i];
    }

    delete[] allowedCategoryIds;
    return writeIdx;
}

int ItemCatalog::getItemsBySeller(int sellerId, AuctionItem*& outResults) const {
    int matchCount = 0;
    for (int i = 0; i < count_; i++) {
        if (items_[i].sellerId == sellerId) {
            matchCount++;
        }
    }
    if (matchCount == 0) {
        outResults = nullptr;
        return 0;
    }

    outResults = new AuctionItem[matchCount];
    int writeIdx = 0;
    for (int i = 0; i < count_; i++) {
        if (items_[i].sellerId == sellerId) {
            outResults[writeIdx++] = items_[i];
        }
    }
    return writeIdx;
}

int ItemCatalog::getFlaggedItems(AuctionItem*& outResults) const {
    int matchCount = 0;
    for (int i = 0; i < count_; i++) {
        if (items_[i].status == AuctionStatus::FLAGGED) {
            matchCount++;
        }
    }
    if (matchCount == 0) {
        outResults = nullptr;
        return 0;
    }

    outResults = new AuctionItem[matchCount];
    int writeIdx = 0;
    for (int i = 0; i < count_; i++) {
        if (items_[i].status == AuctionStatus::FLAGGED) {
            outResults[writeIdx++] = items_[i];
        }
    }
    return writeIdx;
}

int ItemCatalog::getActiveItems(AuctionItem*& outResults) const {
    int matchCount = 0;
    for (int i = 0; i < count_; i++) {
        if (items_[i].status == AuctionStatus::ACTIVE) {
            matchCount++;
        }
    }
    if (matchCount == 0) {
        outResults = nullptr;
        return 0;
    }

    outResults = new AuctionItem[matchCount];
    int writeIdx = 0;
    for (int i = 0; i < count_; i++) {
        if (items_[i].status == AuctionStatus::ACTIVE) {
            outResults[writeIdx++] = items_[i];
        }
    }
    return writeIdx;
}

int ItemCatalog::getExpiredActiveItems(long long nowTimestamp,
                                       AuctionItem*& outResults) const {
    int matchCount = 0;
    for (int i = 0; i < count_; i++) {
        if (items_[i].status == AuctionStatus::ACTIVE &&
            items_[i].isExpired(nowTimestamp)) {
            matchCount++;
        }
    }
    if (matchCount == 0) {
        outResults = nullptr;
        return 0;
    }

    outResults = new AuctionItem[matchCount];
    int writeIdx = 0;
    for (int i = 0; i < count_; i++) {
        if (items_[i].status == AuctionStatus::ACTIVE &&
            items_[i].isExpired(nowTimestamp)) {
            outResults[writeIdx++] = items_[i];
        }
    }
    return writeIdx;
}

int ItemCatalog::binarySearchById(const AuctionItem* sortedByIdArr,
                                  int n,
                                  int targetItemId) const {
    if (sortedByIdArr == nullptr || n <= 0) {
        return -1;
    }
    return binarySearchByIdRecursive(sortedByIdArr, 0, n - 1, targetItemId);
}

// ============================================================================
// 3 Custom Sorting Algorithms (Bubble Sort, Insertion Sort, Merge Sort)
// ============================================================================

void ItemCatalog::bubbleSort(AuctionItem* arr,
                             int n,
                             ItemSortField field,
                             bool ascending) const {
    if (arr == nullptr || n <= 1) {
        return;
    }
    long long refNow = getCurrentTimestamp();

    for (int pass = 0; pass < n - 1; pass++) {
        bool swapped = false;
        for (int j = 0; j < n - 1 - pass; j++) {
            if (comesBefore(arr[j + 1], arr[j], field, ascending, refNow)) {
                AuctionItem temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
                swapped = true;
            }
        }
        // Early exit if already sorted (O(n) best case)
        if (!swapped) {
            break;
        }
    }
}

void ItemCatalog::insertionSort(AuctionItem* arr,
                                int n,
                                ItemSortField field,
                                bool ascending) const {
    if (arr == nullptr || n <= 1) {
        return;
    }
    long long refNow = getCurrentTimestamp();

    for (int i = 1; i < n; i++) {
        AuctionItem key = arr[i];
        int j = i - 1;
        while (j >= 0 && comesBefore(key, arr[j], field, ascending, refNow)) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

void ItemCatalog::mergeSort(AuctionItem* arr,
                            int n,
                            ItemSortField field,
                            bool ascending) const {
    if (arr == nullptr || n <= 1) {
        return;
    }
    long long refNow = getCurrentTimestamp();
    AuctionItem* tempBuffer = new AuctionItem[n];
    mergeSortRecursive(arr, tempBuffer, 0, n - 1, field, ascending, refNow);
    delete[] tempBuffer;
}

void ItemCatalog::sortItems(AuctionItem* arr,
                            int n,
                            SortAlgorithm algo,
                            ItemSortField field,
                            bool ascending) const {
    switch (algo) {
        case SortAlgorithm::MERGE_SORT:
            mergeSort(arr, n, field, ascending);
            break;
        case SortAlgorithm::INSERTION_SORT:
            insertionSort(arr, n, field, ascending);
            break;
        case SortAlgorithm::BUBBLE_SORT:
            bubbleSort(arr, n, field, ascending);
            break;
    }
}

// ============================================================================
// Metadata & Persistence Exports
// ============================================================================

int ItemCatalog::getItemCount() const {
    return count_;
}

int ItemCatalog::getNextItemId() const {
    return nextItemId_;
}

int ItemCatalog::exportAllItems(AuctionItem*& outItems) const {
    if (count_ <= 0) {
        outItems = nullptr;
        return 0;
    }
    outItems = new AuctionItem[count_];
    for (int i = 0; i < count_; i++) {
        outItems[i] = items_[i];
    }
    return count_;
}
