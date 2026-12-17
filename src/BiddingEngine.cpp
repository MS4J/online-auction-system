#ifndef BIDDING_ENGINE_CPP
#define BIDDING_ENGINE_CPP

#include "Models.cpp"

// Binary Max-Heap (Priority Queue): highest bid amount is always at index 0.
class MaxBidHeap {
private:
    Bid* heap_;
    int size_;
    int capacity_;

    bool hasHigherPriority(const Bid& a, const Bid& b) const {
        if (a.amount != b.amount) return a.amount > b.amount;
        if (a.timestamp != b.timestamp) return a.timestamp < b.timestamp;
        return a.bidId < b.bidId;
    }

    void siftUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;
            if (!hasHigherPriority(heap_[index], heap_[parent])) break;
            Bid tmp = heap_[index];
            heap_[index] = heap_[parent];
            heap_[parent] = tmp;
            index = parent;
        }
    }

    void siftDown(int index) {
        while (true) {
            int left = 2 * index + 1;
            int right = 2 * index + 2;
            int best = index;
            if (left < size_ && hasHigherPriority(heap_[left], heap_[best])) best = left;
            if (right < size_ && hasHigherPriority(heap_[right], heap_[best])) best = right;
            if (best == index) break;
            Bid tmp = heap_[index];
            heap_[index] = heap_[best];
            heap_[best] = tmp;
            index = best;
        }
    }

public:
    MaxBidHeap() : size_(0), capacity_(16) { heap_ = new Bid[capacity_]; }
    ~MaxBidHeap() { delete[] heap_; }

    void push(const Bid& bid) {
        if (size_ >= capacity_) growArray(heap_, size_, capacity_);
        heap_[size_] = bid;
        siftUp(size_++);
    }

    bool peekMax(Bid& outTopBid) const {
        if (size_ <= 0) return false;
        outTopBid = heap_[0];
        return true;
    }

    bool extractMax(Bid& outTopBid) {
        if (size_ <= 0) return false;
        outTopBid = heap_[0];
        heap_[0] = heap_[--size_];
        if (size_ > 0) siftDown(0);
        return true;
    }

    bool removeBidById(int bidId) {
        for (int i = 0; i < size_; i++) {
            if (heap_[i].bidId == bidId) {
                heap_[i] = heap_[--size_];
                if (i < size_) {
                    siftUp(i);
                    siftDown(i);
                }
                return true;
            }
        }
        return false;
    }

    int size() const { return size_; }
};

struct ItemHeapBucketNode {
    int itemId;
    MaxBidHeap* heap;
    ItemHeapBucketNode* next;

    ItemHeapBucketNode(int id, MaxBidHeap* h) : itemId(id), heap(h), next(nullptr) {}
};

// Hash Map mapping each item ID to its MaxBidHeap.
class BiddingEngine {
private:
    static const int BUCKET_COUNT = 101;
    ItemHeapBucketNode* buckets_[BUCKET_COUNT];
    int nextBidId_;

    int hashItemId(int itemId) const {
        int mod = itemId % BUCKET_COUNT;
        return (mod < 0) ? (mod + BUCKET_COUNT) : mod;
    }

    MaxBidHeap* findHeap(int itemId) const {
        if (itemId <= 0) return nullptr;
        for (ItemHeapBucketNode* cur = buckets_[hashItemId(itemId)]; cur; cur = cur->next) {
            if (cur->itemId == itemId) return cur->heap;
        }
        return nullptr;
    }

    MaxBidHeap* getOrCreateHeap(int itemId) {
        MaxBidHeap* existing = findHeap(itemId);
        if (existing) return existing;

        MaxBidHeap* h = new MaxBidHeap();
        int idx = hashItemId(itemId);
        ItemHeapBucketNode* node = new ItemHeapBucketNode(itemId, h);
        node->next = buckets_[idx];
        buckets_[idx] = node;
        return h;
    }

    void syncItemFromHeap(AuctionItem& item, MaxBidHeap* heap) {
        Bid top;
        if (heap && heap->peekMax(top)) {
            item.currentHighestBid = top.amount;
            item.leadingBidderId = top.bidderId;
            item.leadingBidderUsername = top.bidderUsername;
            item.bidCount = heap->size();
        } else {
            item.currentHighestBid = 0.0;
            item.leadingBidderId = -1;
            item.leadingBidderUsername = "None";
            item.bidCount = 0;
        }
    }

public:
    BiddingEngine() : nextBidId_(1) {
        for (int i = 0; i < BUCKET_COUNT; i++) buckets_[i] = nullptr;
    }

    ~BiddingEngine() { clear(); }

    void clear() {
        for (int i = 0; i < BUCKET_COUNT; i++) {
            ItemHeapBucketNode* cur = buckets_[i];
            while (cur) {
                ItemHeapBucketNode* next = cur->next;
                delete cur->heap;
                delete cur;
                cur = next;
            }
            buckets_[i] = nullptr;
        }
        nextBidId_ = 1;
    }

    bool placeBid(AuctionItem& item, int bidderId, const string& bidderUsername,
                  double amount, Bid& outCreatedBid, int& outPreviousLeaderId,
                  string* outError = nullptr) {
        outPreviousLeaderId = -1;
        if (item.status != AuctionStatus::ACTIVE)
            return failMsg(outError, "Cannot bid: auction is not ACTIVE (status: " + auctionStatusToString(item.status) + ").");
        if (item.isExpired()) return failMsg(outError, "Cannot bid: this auction has already expired.");
        if (bidderId == item.sellerId) return failMsg(outError, "Sellers cannot place bids on their own listings.");
        if (amount <= 0.0) return failMsg(outError, "Bid amount must be greater than zero.");

        if (item.bidCount == 0 && amount < item.basePrice)
            return failMsg(outError, "Opening bid must be at least the base price (PKR " + formatMoney(item.basePrice) + ").");
        if (item.bidCount > 0 && amount <= item.currentHighestBid)
            return failMsg(outError, "Bid must strictly exceed the current highest bid (PKR " + formatMoney(item.currentHighestBid) + ").");

        if (item.bidCount > 0 && item.leadingBidderId > 0 && item.leadingBidderId != bidderId) {
            outPreviousLeaderId = item.leadingBidderId;
        }

        Bid newBid{nextBidId_++, item.itemId, bidderId, bidderUsername, amount, getCurrentTimestamp(), false};
        MaxBidHeap* heap = getOrCreateHeap(item.itemId);
        heap->push(newBid);
        syncItemFromHeap(item, heap);
        outCreatedBid = newBid;
        return true;
    }

    void loadHistoricalBid(const Bid& bid) {
        if (bid.bidId >= nextBidId_) nextBidId_ = bid.bidId + 1;
        if (!bid.isRetracted && bid.itemId > 0) {
            getOrCreateHeap(bid.itemId)->push(bid);
        }
    }

    bool removeRetractedBidAndSyncItem(AuctionItem& item, int bidId) {
        MaxBidHeap* heap = findHeap(item.itemId);
        if (!heap || !heap->removeBidById(bidId)) return false;
        syncItemFromHeap(item, heap);
        return true;
    }

    bool extractWinningBid(int itemId, Bid& outWinningBid) {
        MaxBidHeap* heap = findHeap(itemId);
        return heap ? heap->extractMax(outWinningBid) : false;
    }
};

#endif
