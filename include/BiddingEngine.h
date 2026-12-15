#ifndef BIDDING_ENGINE_H
#define BIDDING_ENGINE_H

// ============================================================================
// File: include/BiddingEngine.h
// Project: Online Auction Management System (CS-222 DSA Semester Project)
// Feature: Feature 3 — Live Bidding & Real-Time Highest Bid Tracking
// DSA Concepts:
//   1. Max-Heap / Priority Queue (Array-based binary heap per auction item)
//      - O(log n) bid insertion (siftUp)
//      - O(1) highest bid lookup (peekMax)
//      - O(log n) winner extraction (extractMax / siftDown)
//   2. Custom Hash Table with Separate Chaining mapping itemId -> MaxBidHeap*
//   3. Classes with Nodes (ItemHeapBucketNode)
// ============================================================================

#include "Models.h"
#include <string>

// Array-based Binary Max-Heap storing active Bids for a single AuctionItem.
// Higher `amount` has higher priority; ties break by earlier `timestamp`.
class MaxBidHeap {
private:
    Bid* heap_;      // Dynamic resizing array backing the complete binary tree
    int size_;       // Number of active bids currently in the heap
    int capacity_;   // Allocated capacity of heap_

    // Doubles heap_ capacity when full. Time Complexity: O(N)
    void resize(int newCapacity);

    // Returns true if bid `a` has strictly higher priority than bid `b`. Time: O(1)
    bool hasHigherPriority(const Bid& a, const Bid& b) const;

    // Restores Max-Heap property upward from index. Time Complexity: O(log N)
    void siftUp(int index);

    // Restores Max-Heap property downward from index. Time Complexity: O(log N)
    void siftDown(int index);

public:
    explicit MaxBidHeap(int initialCapacity = 16);
    ~MaxBidHeap();

    // Prevent accidental shallow copying (Rule of Three)
    MaxBidHeap(const MaxBidHeap&) = delete;
    MaxBidHeap& operator=(const MaxBidHeap&) = delete;

    // Inserts a new bid into the Max-Heap. Time Complexity: O(log N)
    void push(const Bid& bid);

    // Reads highest bid without removing it. Time Complexity: O(1)
    bool peekMax(Bid& outTopBid) const;

    // Removes and returns the highest bid. Time Complexity: O(log N)
    bool extractMax(Bid& outTopBid);

    // Removes a specific retracted bid by bidId and restores heap invariant.
    // Time Complexity: O(N) search + O(log N) heapify
    bool removeBidById(int bidId, Bid* outRemovedBid = nullptr);

    // Returns number of active bids in this item's heap. Time Complexity: O(1)
    int size() const;

    // Returns true if no bids exist in this heap. Time Complexity: O(1)
    bool isEmpty() const;

    // Empties the heap without releasing buffer capacity. Time Complexity: O(1)
    void clear();
};

// Separate-chaining Hash Node mapping an auction itemId to its MaxBidHeap
struct ItemHeapBucketNode {
    int itemId;
    MaxBidHeap* heap;
    ItemHeapBucketNode* next;

    ItemHeapBucketNode(int id, MaxBidHeap* itemHeap)
        : itemId(id), heap(itemHeap), next(nullptr) {}
};

class BiddingEngine {
public:
    static const int DEFAULT_BUCKET_COUNT = 101;

private:
    ItemHeapBucketNode** buckets_; // Hash Table: itemId -> MaxBidHeap*
    int bucketCount_;
    int nextBidId_;                // Auto-incrementing Bid ID generator

    // Hash function for integer itemId. Time Complexity: O(1)
    int hashItemId(int itemId) const;

    // Finds existing heap for itemId (returns nullptr if none). Time: O(1) avg
    MaxBidHeap* findHeap(int itemId) const;

    // Finds existing heap or allocates a new MaxBidHeap for itemId. Time: O(1) avg
    MaxBidHeap* getOrCreateHeap(int itemId);

public:
    explicit BiddingEngine(int bucketCount = DEFAULT_BUCKET_COUNT);
    ~BiddingEngine();

    // Prevent accidental shallow copying (Rule of Three)
    BiddingEngine(const BiddingEngine&) = delete;
    BiddingEngine& operator=(const BiddingEngine&) = delete;

    // Frees all item heaps and resets ID counter. Time Complexity: O(M + B)
    void clear();

    // Validates bid rules (ACTIVE status, not expired, bidder != seller,
    // amount beats current highest / base price), pushes into item's MaxBidHeap,
    // updates `item` live fields, and returns `outPreviousLeaderId` (-1 if none)
    // so the caller can dispatch an OUTBID notification (Req 1.4, 3.1–3.3).
    // Time Complexity: O(log N)
    bool placeBid(AuctionItem& item,
                  int bidderId,
                  const std::string& bidderUsername,
                  double amount,
                  Bid& outCreatedBid,
                  int& outPreviousLeaderId,
                  std::string* outError = nullptr);

    // Rebuilds item Max-Heaps from bids loaded via FileStorage (skips retracted bids).
    // Updates nextBidId_ automatically. Time Complexity: O(log N)
    void loadHistoricalBid(const Bid& bid);

    // Retrieves real-time highest bid for an item in O(1) time (Req 1.5, 2.3).
    bool getHighestBid(int itemId, Bid& outTopBid) const;

    // Removes a retracted bid from the item's MaxBidHeap and restores `item`'s
    // currentHighestBid, leadingBidderId, leadingBidderUsername, and bidCount
    // to the next highest valid bid (Breakdown 4.3).
    // Time Complexity: O(N)
    bool removeRetractedBidAndSyncItem(AuctionItem& item,
                                       int bidId,
                                       Bid* outNewTopBid = nullptr);

    // Extracts the winning (maximum) bid when finalizing/closing an auction
    // (Breakdown 6.2). Time Complexity: O(log N)
    bool extractWinningBid(int itemId, Bid& outWinningBid);

    // Returns number of active (non-retracted) bids for an item. Time: O(1) avg
    int getActiveBidCountForItem(int itemId) const;

    // Returns next bid ID to be issued. Time Complexity: O(1)
    int getNextBidId() const;
};

#endif // BIDDING_ENGINE_H
