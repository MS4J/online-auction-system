#ifndef BIDDING_ENGINE_H
#define BIDDING_ENGINE_H

#include "Models.h"
#include <string>

// Max-heap of bids for one item (higher amount wins; earlier time breaks ties).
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
    explicit MaxBidHeap(int initialCapacity = 16);
    ~MaxBidHeap();

    MaxBidHeap(const MaxBidHeap&) = delete;
    MaxBidHeap& operator=(const MaxBidHeap&) = delete;

    void push(const Bid& bid);
    bool peekMax(Bid& outTopBid) const;
    bool extractMax(Bid& outTopBid);
    bool removeBidById(int bidId, Bid* outRemovedBid = nullptr);

    int size() const;
    bool isEmpty() const;
    void clear();
};

struct ItemHeapBucketNode {
    int itemId;
    MaxBidHeap* heap;
    ItemHeapBucketNode* next;

    ItemHeapBucketNode(int id, MaxBidHeap* itemHeap)
        : itemId(id), heap(itemHeap), next(nullptr) {}
};

// Maps each item ID to its bid max-heap using a hash table.
class BiddingEngine {
public:
    static const int DEFAULT_BUCKET_COUNT = 101;

private:
    ItemHeapBucketNode** buckets_;
    int bucketCount_;
    int nextBidId_;

    int hashItemId(int itemId) const;
    MaxBidHeap* findHeap(int itemId) const;
    MaxBidHeap* getOrCreateHeap(int itemId);

public:
    explicit BiddingEngine(int bucketCount = DEFAULT_BUCKET_COUNT);
    ~BiddingEngine();

    BiddingEngine(const BiddingEngine&) = delete;
    BiddingEngine& operator=(const BiddingEngine&) = delete;

    void clear();

    // Validates the bid, adds it to the heap, and returns the previous leader ID (-1 if none).
    bool placeBid(AuctionItem& item,
                  int bidderId,
                  const std::string& bidderUsername,
                  double amount,
                  Bid& outCreatedBid,
                  int& outPreviousLeaderId,
                  std::string* outError = nullptr);

    void loadHistoricalBid(const Bid& bid);
    bool getHighestBid(int itemId, Bid& outTopBid) const;

    bool removeRetractedBidAndSyncItem(AuctionItem& item,
                                       int bidId,
                                       Bid* outNewTopBid = nullptr);

    bool extractWinningBid(int itemId, Bid& outWinningBid);
    int getActiveBidCountForItem(int itemId) const;
    int getNextBidId() const;
};

#endif
