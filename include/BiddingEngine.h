#ifndef BIDDING_ENGINE_H
#define BIDDING_ENGINE_H

#include "Models.h"
#include <string>

// Binary Max-Heap (Priority Queue): highest bid amount is always at index 0.
class MaxBidHeap {
private:
    Bid* heap_;
    int size_;
    int capacity_;

    void resize(int newCapacity);
    bool hasHigherPriority(const Bid& a, const Bid& b) const;
    void siftUp(int index);
    void siftDown(int index);

public:
    MaxBidHeap();
    ~MaxBidHeap();

    void push(const Bid& bid);
    bool peekMax(Bid& outTopBid) const;
    bool extractMax(Bid& outTopBid);
    bool removeBidById(int bidId);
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

    int hashItemId(int itemId) const;
    MaxBidHeap* findHeap(int itemId) const;
    MaxBidHeap* getOrCreateHeap(int itemId);

public:
    BiddingEngine();
    ~BiddingEngine();

    void clear();
    bool placeBid(AuctionItem& item, int bidderId, const std::string& bidderUsername,
                  double amount, Bid& outCreatedBid, int& outPreviousLeaderId,
                  std::string* outError = nullptr);
    void loadHistoricalBid(const Bid& bid);
    bool removeRetractedBidAndSyncItem(AuctionItem& item, int bidId);
    bool extractWinningBid(int itemId, Bid& outWinningBid);
};

#endif
