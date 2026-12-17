#include "ItemCatalog.h"

using namespace std;

static bool intInArray(const int* arr, int count, int target) {
    for (int i = 0; i < count; i++) {
        if (arr[i] == target) return true;
    }
    return false;
}

static bool containsNoCase(const string& haystack, const string& needle) {
    if (needle.empty()) return true;
    return toLowerText(haystack).find(toLowerText(needle)) != string::npos;
}

ItemCatalog::ItemCatalog() : count_(0), capacity_(32), nextItemId_(1) {
    items_ = new AuctionItem[capacity_];
    for (int i = 0; i < BUCKET_COUNT; i++) idBuckets_[i] = nullptr;
}

ItemCatalog::~ItemCatalog() {
    clearIndexTable();
    delete[] items_;
}

void ItemCatalog::resizeArray(int newCapacity) {
    AuctionItem* buf = new AuctionItem[newCapacity];
    for (int i = 0; i < count_; i++) buf[i] = items_[i];
    delete[] items_;
    items_ = buf;
    capacity_ = newCapacity;
}

// Modulo hash for O(1) average item lookup by ID.
int ItemCatalog::hashItemId(int itemId) const {
    int mod = itemId % BUCKET_COUNT;
    return (mod < 0) ? (mod + BUCKET_COUNT) : mod;
}

void ItemCatalog::putIndex(int itemId, int arrayIndex) {
    int idx = hashItemId(itemId);
    for (ItemIndexNode* cur = idBuckets_[idx]; cur; cur = cur->next) {
        if (cur->itemId == itemId) {
            cur->arrayIndex = arrayIndex;
            return;
        }
    }
    ItemIndexNode* node = new ItemIndexNode(itemId, arrayIndex);
    node->next = idBuckets_[idx];
    idBuckets_[idx] = node;
}

void ItemCatalog::clearIndexTable() {
    for (int i = 0; i < BUCKET_COUNT; i++) {
        ItemIndexNode* cur = idBuckets_[i];
        while (cur) {
            ItemIndexNode* next = cur->next;
            delete cur;
            cur = next;
        }
        idBuckets_[i] = nullptr;
    }
}

void ItemCatalog::rebuildIndexTable() {
    clearIndexTable();
    for (int i = 0; i < count_; i++) putIndex(items_[i].itemId, i);
}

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
    string cleanTitle = trimText(title);
    if (cleanTitle.empty()) { failMsg(outError, "Item title cannot be empty."); return -1; }
    if (basePrice <= 0.0) { failMsg(outError, "Base price must be greater than zero."); return -1; }
    if (durationSeconds <= 0) { failMsg(outError, "Auction duration must be positive."); return -1; }

    if (count_ >= capacity_) resizeArray(capacity_ * 2);

    long long now = getCurrentTimestamp();
    int id = nextItemId_++;
    items_[count_] = AuctionItem{id, cleanTitle, trimText(description), categoryId, categoryName,
                                 sellerId, sellerUsername, basePrice, 0.0, -1, "None", 0,
                                 now, now + durationSeconds, AuctionStatus::ACTIVE, isFeatured};
    putIndex(id, count_);
    count_++;
    return id;
}

bool ItemCatalog::insertLoadedItem(const AuctionItem& item) {
    if (item.itemId <= 0 || findById(item.itemId) != nullptr) return false;
    if (count_ >= capacity_) resizeArray(capacity_ * 2);

    items_[count_] = item;
    putIndex(item.itemId, count_);
    count_++;
    if (item.itemId >= nextItemId_) nextItemId_ = item.itemId + 1;
    return true;
}

bool ItemCatalog::updateListing(int itemId, int requestingSellerId, const string& newTitle,
                                const string& newDescription, double newBasePrice,
                                long long additionalSeconds, string* outError) {
    AuctionItem* item = findById(itemId);
    if (!item) return failMsg(outError, "Auction item not found.");
    if (item->sellerId != requestingSellerId) return failMsg(outError, "Permission denied: you do not own this listing.");
    if (item->status != AuctionStatus::ACTIVE) return failMsg(outError, "Only ACTIVE listings can be updated.");

    if (!trimText(newTitle).empty()) item->title = trimText(newTitle);
    if (!trimText(newDescription).empty()) item->description = trimText(newDescription);
    if (newBasePrice > 0.0 && newBasePrice != item->basePrice) {
        if (item->bidCount > 0) return failMsg(outError, "Cannot change base price after bids have already been placed.");
        item->basePrice = newBasePrice;
    }
    if (additionalSeconds > 0) item->closingTime += additionalSeconds;
    return true;
}

bool ItemCatalog::cancelListing(int itemId, int requestingSellerId, string* outError) {
    AuctionItem* item = findById(itemId);
    if (!item) return failMsg(outError, "Auction item not found.");
    if (item->sellerId != requestingSellerId) return failMsg(outError, "Permission denied: you can only cancel your own listings.");
    if (item->status != AuctionStatus::ACTIVE) return failMsg(outError, "Only ACTIVE listings can be cancelled.");
    if (item->bidCount > 0) return failMsg(outError, "Cannot cancel an auction that already has active bids.");

    item->status = AuctionStatus::CANCELLED;
    item->isFeatured = false;
    return true;
}

bool ItemCatalog::markAuctionClosed(int itemId) {
    AuctionItem* item = findById(itemId);
    if (!item) return false;
    item->status = AuctionStatus::CLOSED;
    item->isFeatured = false;
    return true;
}

bool ItemCatalog::flagListing(int itemId, string* outError) {
    AuctionItem* item = findById(itemId);
    if (!item) return failMsg(outError, "Auction item not found.");
    if (item->status == AuctionStatus::CLOSED || item->status == AuctionStatus::CANCELLED)
        return failMsg(outError, "Cannot flag a closed or cancelled listing.");
    item->status = AuctionStatus::FLAGGED;
    item->isFeatured = false;
    return true;
}

bool ItemCatalog::approveFlaggedListing(int itemId, string* outError) {
    AuctionItem* item = findById(itemId);
    if (!item) return failMsg(outError, "Auction item not found.");
    if (item->status != AuctionStatus::FLAGGED) return failMsg(outError, "Listing is not currently flagged.");
    item->status = AuctionStatus::ACTIVE;
    return true;
}

bool ItemCatalog::removeListingByAdmin(int itemId, string* outError) {
    AuctionItem* item = findById(itemId);
    if (!item) return failMsg(outError, "Auction item ID not found.");

    int foundIdx = (int)(item - items_);
    for (int i = foundIdx; i < count_ - 1; i++) items_[i] = items_[i + 1];
    count_--;
    rebuildIndexTable();
    return true;
}

AuctionItem* ItemCatalog::findById(int itemId) const {
    if (itemId <= 0) return nullptr;
    for (ItemIndexNode* cur = idBuckets_[hashItemId(itemId)]; cur; cur = cur->next) {
        if (cur->itemId == itemId) return &items_[cur->arrayIndex];
    }
    return nullptr;
}

int ItemCatalog::searchByKeyword(const string& keyword, AuctionItem*& outResults, bool activeOnly) const {
    if (count_ <= 0) { outResults = nullptr; return 0; }
    string kw = trimText(keyword);
    outResults = new AuctionItem[count_];
    int n = 0;
    for (int i = 0; i < count_; i++) {
        if (activeOnly && items_[i].status != AuctionStatus::ACTIVE) continue;
        if (kw.empty() || containsNoCase(items_[i].title, kw) ||
            containsNoCase(items_[i].description, kw) || containsNoCase(items_[i].categoryName, kw)) {
            outResults[n++] = items_[i];
        }
    }
    if (n == 0) { delete[] outResults; outResults = nullptr; }
    return n;
}

int ItemCatalog::filterItems(const CategoryTree* tree, int categoryId, double minPrice,
                             double maxPrice, bool activeOnly, AuctionItem*& outResults) const {
    if (count_ <= 0) { outResults = nullptr; return 0; }

    int* catIds = nullptr;
    int catCount = 0;
    if (categoryId > 0) {
        if (tree) {
            catCount = tree->getSubtreeCategoryIds(categoryId, catIds);
            if (catCount == 0) { outResults = nullptr; return 0; }
        } else {
            catIds = new int[1]{categoryId};
            catCount = 1;
        }
    }

    outResults = new AuctionItem[count_];
    int n = 0;
    for (int i = 0; i < count_; i++) {
        if (activeOnly && items_[i].status != AuctionStatus::ACTIVE) continue;
        if (categoryId > 0 && !intInArray(catIds, catCount, items_[i].categoryId)) continue;
        double price = items_[i].getEffectivePrice();
        if (minPrice >= 0.0 && price < minPrice) continue;
        if (maxPrice >= 0.0 && price > maxPrice) continue;
        outResults[n++] = items_[i];
    }

    delete[] catIds;
    if (n == 0) { delete[] outResults; outResults = nullptr; }
    return n;
}

int ItemCatalog::getItemsBySeller(int sellerId, AuctionItem*& outResults) const {
    if (count_ <= 0) { outResults = nullptr; return 0; }
    outResults = new AuctionItem[count_];
    int n = 0;
    for (int i = 0; i < count_; i++) {
        if (items_[i].sellerId == sellerId) outResults[n++] = items_[i];
    }
    if (n == 0) { delete[] outResults; outResults = nullptr; }
    return n;
}

int ItemCatalog::getActiveItems(AuctionItem*& outResults) const {
    if (count_ <= 0) { outResults = nullptr; return 0; }
    outResults = new AuctionItem[count_];
    int n = 0;
    for (int i = 0; i < count_; i++) {
        if (items_[i].status == AuctionStatus::ACTIVE) outResults[n++] = items_[i];
    }
    if (n == 0) { delete[] outResults; outResults = nullptr; }
    return n;
}

int ItemCatalog::getExpiredActiveItems(long long nowTimestamp, AuctionItem*& outResults) const {
    if (count_ <= 0) { outResults = nullptr; return 0; }
    outResults = new AuctionItem[count_];
    int n = 0;
    for (int i = 0; i < count_; i++) {
        if (items_[i].status == AuctionStatus::ACTIVE && items_[i].isExpired(nowTimestamp)) {
            outResults[n++] = items_[i];
        }
    }
    if (n == 0) { delete[] outResults; outResults = nullptr; }
    return n;
}

// Recursive Binary Search O(log n) on items sorted by itemId.
int ItemCatalog::binarySearchRec(const AuctionItem* arr, int left, int right, int targetItemId) const {
    if (left > right) return -1;
    int mid = left + (right - left) / 2;
    if (arr[mid].itemId == targetItemId) return mid;
    if (targetItemId < arr[mid].itemId) return binarySearchRec(arr, left, mid - 1, targetItemId);
    return binarySearchRec(arr, mid + 1, right, targetItemId);
}

int ItemCatalog::binarySearchById(const AuctionItem* sortedArr, int n, int targetItemId) const {
    if (!sortedArr || n <= 0) return -1;
    return binarySearchRec(sortedArr, 0, n - 1, targetItemId);
}

bool ItemCatalog::comesBefore(const AuctionItem& a, const AuctionItem& b,
                              ItemSortField field, bool ascending, long long refNow) const {
    int cmp = 0;
    if (field == ItemSortField::EFFECTIVE_PRICE) {
        double pa = a.getEffectivePrice(), pb = b.getEffectivePrice();
        cmp = (pa < pb) ? -1 : ((pa > pb) ? 1 : 0);
    } else if (field == ItemSortField::BASE_PRICE) {
        cmp = (a.basePrice < b.basePrice) ? -1 : ((a.basePrice > b.basePrice) ? 1 : 0);
    } else if (field == ItemSortField::CURRENT_HIGHEST_BID) {
        cmp = (a.currentHighestBid < b.currentHighestBid) ? -1 : ((a.currentHighestBid > b.currentHighestBid) ? 1 : 0);
    } else if (field == ItemSortField::REMAINING_TIME) {
        long long ra = a.getRemainingSeconds(refNow), rb = b.getRemainingSeconds(refNow);
        cmp = (ra < rb) ? -1 : ((ra > rb) ? 1 : 0);
    } else if (field == ItemSortField::BID_COUNT) {
        cmp = (a.bidCount < b.bidCount) ? -1 : ((a.bidCount > b.bidCount) ? 1 : 0);
    } else {
        cmp = (a.itemId < b.itemId) ? -1 : ((a.itemId > b.itemId) ? 1 : 0);
    }
    if (cmp == 0) return a.itemId < b.itemId;
    return ascending ? (cmp < 0) : (cmp > 0);
}

void ItemCatalog::mergeHalves(AuctionItem* arr, AuctionItem* temp, int left, int mid, int right,
                              ItemSortField field, bool ascending, long long refNow) const {
    int i = left, j = mid + 1, k = left;
    while (i <= mid && j <= right) {
        if (!comesBefore(arr[j], arr[i], field, ascending, refNow)) temp[k++] = arr[i++];
        else temp[k++] = arr[j++];
    }
    while (i <= mid) temp[k++] = arr[i++];
    while (j <= right) temp[k++] = arr[j++];
    for (int idx = left; idx <= right; idx++) arr[idx] = temp[idx];
}

void ItemCatalog::mergeSortRec(AuctionItem* arr, AuctionItem* temp, int left, int right,
                               ItemSortField field, bool ascending, long long refNow) const {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSortRec(arr, temp, left, mid, field, ascending, refNow);
    mergeSortRec(arr, temp, mid + 1, right, field, ascending, refNow);
    mergeHalves(arr, temp, left, mid, right, field, ascending, refNow);
}

// Bubble Sort O(n^2) with early exit when already sorted.
void ItemCatalog::bubbleSort(AuctionItem* arr, int n, ItemSortField field, bool ascending) const {
    if (!arr || n <= 1) return;
    long long refNow = getCurrentTimestamp();
    for (int pass = 0; pass < n - 1; pass++) {
        bool swapped = false;
        for (int j = 0; j < n - 1 - pass; j++) {
            if (comesBefore(arr[j + 1], arr[j], field, ascending, refNow)) {
                AuctionItem tmp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = tmp;
                swapped = true;
            }
        }
        if (!swapped) break;
    }
}

// Insertion Sort O(n^2) worst, O(n) best.
void ItemCatalog::insertionSort(AuctionItem* arr, int n, ItemSortField field, bool ascending) const {
    if (!arr || n <= 1) return;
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

// Merge Sort O(n log n) recursive divide-and-conquer.
void ItemCatalog::mergeSort(AuctionItem* arr, int n, ItemSortField field, bool ascending) const {
    if (!arr || n <= 1) return;
    AuctionItem* temp = new AuctionItem[n];
    mergeSortRec(arr, temp, 0, n - 1, field, ascending, getCurrentTimestamp());
    delete[] temp;
}

void ItemCatalog::sortItems(AuctionItem* arr, int n, SortAlgorithm algo,
                            ItemSortField field, bool ascending) const {
    if (algo == SortAlgorithm::INSERTION_SORT) insertionSort(arr, n, field, ascending);
    else if (algo == SortAlgorithm::BUBBLE_SORT) bubbleSort(arr, n, field, ascending);
    else mergeSort(arr, n, field, ascending);
}

int ItemCatalog::exportAllItems(AuctionItem*& outItems) const {
    if (count_ <= 0) { outItems = nullptr; return 0; }
    outItems = new AuctionItem[count_];
    for (int i = 0; i < count_; i++) outItems[i] = items_[i];
    return count_;
}
