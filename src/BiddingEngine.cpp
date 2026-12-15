// ============================================================================
// File: src/BiddingEngine.cpp
// Project: Online Auction Management System (CS-222 DSA Semester Project)
// Feature: Feature 3 — Live Bidding & Real-Time Highest Bid Tracking
// DSA Concepts:
//   - Array-based Binary Max-Heap / Priority Queue (per auction item)
//     * push():       O(log n) via siftUp
//     * peekMax():    O(1)
//     * extractMax(): O(log n) via siftDown
//   - Separate-Chaining Hash Table (itemId -> MaxBidHeap*)
// ============================================================================

#include "BiddingEngine.h"
#include <iomanip>
#include <sstream>

using namespace std;

static string formatBidAmount(double amount) {
    ostringstream oss;
    oss << fixed << setprecision(2) << amount;
    return oss.str();
}

// ============================================================================
// MaxBidHeap (Array-Based Binary Max-Heap)
// ============================================================================

MaxBidHeap::MaxBidHeap(int initialCapacity)
    : heap_(nullptr),
      size_(0),
      capacity_(initialCapacity > 0 ? initialCapacity : 16) {
    heap_ = new Bid[capacity_];
}

MaxBidHeap::~MaxBidHeap() {
    delete[] heap_;
    heap_ = nullptr;
    size_ = 0;
    capacity_ = 0;
}

void MaxBidHeap::resize(int newCapacity) {
    if (newCapacity <= capacity_) {
        return;
    }
    Bid* newBuffer = new Bid[newCapacity];
    for (int i = 0; i < size_; i++) {
        newBuffer[i] = heap_[i];
    }
    delete[] heap_;
    heap_ = newBuffer;
    capacity_ = newCapacity;
}

bool MaxBidHeap::hasHigherPriority(const Bid& a, const Bid& b) const {
    if (a.amount != b.amount) {
        return a.amount > b.amount;
    }
    // Earlier timestamp wins ties on equal bid amounts
    if (a.timestamp != b.timestamp) {
        return a.timestamp < b.timestamp;
    }
    return a.bidId < b.bidId;
}

void MaxBidHeap::siftUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (hasHigherPriority(heap_[index], heap_[parent])) {
            Bid temp = heap_[index];
            heap_[index] = heap_[parent];
            heap_[parent] = temp;
            index = parent;
        } else {
            break;
        }
    }
}

void MaxBidHeap::siftDown(int index) {
    while (true) {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int best = index;

        if (left < size_ && hasHigherPriority(heap_[left], heap_[best])) {
            best = left;
        }
        if (right < size_ && hasHigherPriority(heap_[right], heap_[best])) {
            best = right;
        }

        if (best == index) {
            break;
        }

        Bid temp = heap_[index];
        heap_[index] = heap_[best];
        heap_[best] = temp;
        index = best;
    }
}

void MaxBidHeap::push(const Bid& bid) {
    if (size_ >= capacity_) {
        resize(capacity_ * 2);
    }
    heap_[size_] = bid;
    siftUp(size_);
    size_++;
}

bool MaxBidHeap::peekMax(Bid& outTopBid) const {
    if (size_ <= 0) {
        return false;
    }
    outTopBid = heap_[0];
    return true;
}

bool MaxBidHeap::extractMax(Bid& outTopBid) {
    if (size_ <= 0) {
        return false;
    }
    outTopBid = heap_[0];
    size_--;
    if (size_ > 0) {
        heap_[0] = heap_[size_];
        siftDown(0);
    }
    return true;
}

bool MaxBidHeap::removeBidById(int bidId, Bid* outRemovedBid) {
    int foundIdx = -1;
    for (int i = 0; i < size_; i++) {
        if (heap_[i].bidId == bidId) {
            foundIdx = i;
            break;
        }
    }
    if (foundIdx < 0) {
        return false;
    }

    if (outRemovedBid != nullptr) {
        *outRemovedBid = heap_[foundIdx];
    }

    size_--;
    if (foundIdx < size_) {
        // Move last element into the removed slot and restore heap property
        // in both directions (it may belong higher or lower in the tree).
        heap_[foundIdx] = heap_[size_];
        siftUp(foundIdx);
        siftDown(foundIdx);
    }
    return true;
}

int MaxBidHeap::size() const {
    return size_;
}

bool MaxBidHeap::isEmpty() const {
    return size_ == 0;
}

void MaxBidHeap::clear() {
    size_ = 0;
}

// ============================================================================
// BiddingEngine (Hash Map of itemId -> MaxBidHeap*)
// ============================================================================

BiddingEngine::BiddingEngine(int bucketCount)
    : buckets_(nullptr),
      bucketCount_(bucketCount > 0 ? bucketCount : DEFAULT_BUCKET_COUNT),
      nextBidId_(1) {
    buckets_ = new ItemHeapBucketNode*[bucketCount_];
    for (int i = 0; i < bucketCount_; i++) {
        buckets_[i] = nullptr;
    }
}

BiddingEngine::~BiddingEngine() {
    clear();
    delete[] buckets_;
    buckets_ = nullptr;
}

int BiddingEngine::hashItemId(int itemId) const {
    int mod = itemId % bucketCount_;
    return (mod < 0) ? (mod + bucketCount_) : mod;
}

MaxBidHeap* BiddingEngine::findHeap(int itemId) const {
    if (itemId <= 0) {
        return nullptr;
    }
    int bucketIdx = hashItemId(itemId);
    ItemHeapBucketNode* current = buckets_[bucketIdx];
    while (current != nullptr) {
        if (current->itemId == itemId) {
            return current->heap;
        }
        current = current->next;
    }
    return nullptr;
}

MaxBidHeap* BiddingEngine::getOrCreateHeap(int itemId) {
    MaxBidHeap* existing = findHeap(itemId);
    if (existing != nullptr) {
        return existing;
    }

    MaxBidHeap* newHeap = new MaxBidHeap();
    ItemHeapBucketNode* node = new ItemHeapBucketNode(itemId, newHeap);
    int bucketIdx = hashItemId(itemId);
    node->next = buckets_[bucketIdx];
    buckets_[bucketIdx] = node;
    return newHeap;
}

void BiddingEngine::clear() {
    if (buckets_ != nullptr) {
        for (int i = 0; i < bucketCount_; i++) {
            ItemHeapBucketNode* current = buckets_[i];
            while (current != nullptr) {
                ItemHeapBucketNode* nextNode = current->next;
                delete current->heap;
                delete current;
                current = nextNode;
            }
            buckets_[i] = nullptr;
        }
    }
    nextBidId_ = 1;
}

bool BiddingEngine::placeBid(AuctionItem& item,
                             int bidderId,
                             const string& bidderUsername,
                             double amount,
                             Bid& outCreatedBid,
                             int& outPreviousLeaderId,
                             string* outError) {
    outPreviousLeaderId = -1;

    if (item.itemId <= 0) {
        if (outError != nullptr) {
            *outError = "Invalid auction item.";
        }
        return false;
    }
    if (item.status != AuctionStatus::ACTIVE) {
        if (outError != nullptr) {
            *outError = "Cannot bid: auction is not ACTIVE (status: " +
                        auctionStatusToString(item.status) + ").";
        }
        return false;
    }
    if (item.isExpired()) {
        if (outError != nullptr) {
            *outError = "Cannot bid: this auction has already expired.";
        }
        return false;
    }
    if (bidderId <= 0 || bidderUsername.empty()) {
        if (outError != nullptr) {
            *outError = "Invalid bidder account.";
        }
        return false;
    }
    if (bidderId == item.sellerId) {
        if (outError != nullptr) {
            *outError = "Sellers cannot place bids on their own listings.";
        }
        return false;
    }
    if (amount <= 0.0) {
        if (outError != nullptr) {
            *outError = "Bid amount must be greater than zero.";
        }
        return false;
    }

    // Validate minimum bid threshold
    if (item.bidCount == 0) {
        if (amount < item.basePrice) {
            if (outError != nullptr) {
                *outError = "Opening bid must be at least the base price (PKR " +
                            formatBidAmount(item.basePrice) + ").";
            }
            return false;
        }
    } else {
        if (amount <= item.currentHighestBid) {
            if (outError != nullptr) {
                *outError = "Bid must strictly exceed the current highest bid (PKR " +
                            formatBidAmount(item.currentHighestBid) + ").";
            }
            return false;
        }
    }

    // Record who was previously leading so an OUTBID alert can be sent
    if (item.bidCount > 0 && item.leadingBidderId > 0 && item.leadingBidderId != bidderId) {
        outPreviousLeaderId = item.leadingBidderId;
    }

    Bid newBid(nextBidId_++,
               item.itemId,
               bidderId,
               bidderUsername,
               amount,
               getCurrentTimestamp(),
               false);

    MaxBidHeap* heap = getOrCreateHeap(item.itemId);
    heap->push(newBid);

    Bid topBid;
    if (heap->peekMax(topBid)) {
        item.currentHighestBid = topBid.amount;
        item.leadingBidderId = topBid.bidderId;
        item.leadingBidderUsername = topBid.bidderUsername;
        item.bidCount = heap->size();
    }

    outCreatedBid = newBid;
    return true;
}

void BiddingEngine::loadHistoricalBid(const Bid& bid) {
    if (bid.bidId >= nextBidId_) {
        nextBidId_ = bid.bidId + 1;
    }
    if (bid.isRetracted || bid.itemId <= 0) {
        return;
    }
    MaxBidHeap* heap = getOrCreateHeap(bid.itemId);
    heap->push(bid);
}

bool BiddingEngine::getHighestBid(int itemId, Bid& outTopBid) const {
    MaxBidHeap* heap = findHeap(itemId);
    if (heap == nullptr) {
        return false;
    }
    return heap->peekMax(outTopBid);
}

bool BiddingEngine::removeRetractedBidAndSyncItem(AuctionItem& item,
                                                  int bidId,
                                                  Bid* outNewTopBid) {
    MaxBidHeap* heap = findHeap(item.itemId);
    if (heap == nullptr) {
        return false;
    }
    if (!heap->removeBidById(bidId)) {
        return false;
    }

    Bid newTop;
    if (heap->peekMax(newTop)) {
        item.currentHighestBid = newTop.amount;
        item.leadingBidderId = newTop.bidderId;
        item.leadingBidderUsername = newTop.bidderUsername;
        item.bidCount = heap->size();
        if (outNewTopBid != nullptr) {
            *outNewTopBid = newTop;
        }
    } else {
        item.currentHighestBid = 0.0;
        item.leadingBidderId = -1;
        item.leadingBidderUsername = "None";
        item.bidCount = 0;
        if (outNewTopBid != nullptr) {
            *outNewTopBid = Bid();
        }
    }
    return true;
}

bool BiddingEngine::extractWinningBid(int itemId, Bid& outWinningBid) {
    MaxBidHeap* heap = findHeap(itemId);
    if (heap == nullptr) {
        return false;
    }
    return heap->extractMax(outWinningBid);
}

int BiddingEngine::getActiveBidCountForItem(int itemId) const {
    MaxBidHeap* heap = findHeap(itemId);
    if (heap == nullptr) {
        return 0;
    }
    return heap->size();
}

int BiddingEngine::getNextBidId() const {
    return nextBidId_;
}
