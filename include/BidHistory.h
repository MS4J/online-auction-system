#ifndef BID_HISTORY_H
#define BID_HISTORY_H

// ============================================================================
// File: include/BidHistory.h
// Project: Online Auction Management System (CS-222 DSA Semester Project)
// Feature: Feature 4 — Bid History, Retract/Undo & Audit Trail
// DSA Concepts:
//   1. Doubly Linked List (BidHistoryNode with prev & next) for chronological
//      forward & reverse bid history traversal (Breakdown 4.1)
//   2. Stack using Dynamic Array (BidUndoArrayStack) for bid retraction/undo
//      (Breakdown 4.2 & 4.3)
//   3. Stack using Linked List (AuditLinkedListStack + AuditStackNode) for
//      Admin LIFO bid & dispute audit trail (Breakdown 4.2 & Admin Req 3.4)
//   4. Classes with Nodes (BidHistoryNode, AuditStackNode)
// ============================================================================

#include "Models.h"
#include <string>

// Doubly Linked List Node storing a chronological Bid record
struct BidHistoryNode {
    Bid data;
    BidHistoryNode* prev;
    BidHistoryNode* next;

    explicit BidHistoryNode(const Bid& bid)
        : data(bid), prev(nullptr), next(nullptr) {}
};

// Linked List Stack Node storing an AuditLogEntry for Admin inspection
struct AuditStackNode {
    AuditLogEntry data;
    AuditStackNode* next;

    explicit AuditStackNode(const AuditLogEntry& entry, AuditStackNode* nextNode = nullptr)
        : data(entry), next(nextNode) {}
};

// ----------------------------------------------------------------------------
// Stack Implemented Using Dynamic Array (Satisfies Array-Based Stack Req)
// Supports LIFO bid retraction / undo operations.
// ----------------------------------------------------------------------------
class BidUndoArrayStack {
private:
    Bid* data_;      // Dynamic array backing the stack
    int topIndex_;   // Index of top element (-1 when empty)
    int capacity_;   // Allocated capacity of data_

    // Doubles array capacity when full. Time Complexity: O(N)
    void resize(int newCapacity);

public:
    explicit BidUndoArrayStack(int initialCapacity = 32);
    ~BidUndoArrayStack();

    BidUndoArrayStack(const BidUndoArrayStack&) = delete;
    BidUndoArrayStack& operator=(const BidUndoArrayStack&) = delete;

    // Pushes a bid onto the undo stack. Time Complexity: O(1) amortized
    void push(const Bid& bid);

    // Pops the top bid off the stack. Time Complexity: O(1)
    bool pop(Bid& outBid);

    // Peeks at the top bid without popping. Time Complexity: O(1)
    bool peek(Bid& outBid) const;

    // Uses LIFO stack operations (with an auxiliary array stack) to locate and
    // pop the most recent bid placed by `bidderId` on `itemId`.
    // Time Complexity: O(N)
    bool popLatestForUserAndItem(int bidderId, int itemId, Bid& outBid);

    bool isEmpty() const; // O(1)
    int size() const;     // O(1)
    void clear();         // O(1)
};

// ----------------------------------------------------------------------------
// Stack Implemented Using Linked List (Satisfies Linked-List Stack Req)
// Maintains the global LIFO Audit Trail (most recent events on top) for Admin.
// ----------------------------------------------------------------------------
class AuditLinkedListStack {
private:
    AuditStackNode* top_; // Pointer to most recent audit log node
    int count_;           // Total audit log entries

public:
    AuditLinkedListStack();
    ~AuditLinkedListStack();

    AuditLinkedListStack(const AuditLinkedListStack&) = delete;
    AuditLinkedListStack& operator=(const AuditLinkedListStack&) = delete;

    // Pushes a new AuditLogEntry onto top of linked-list stack. Time: O(1)
    void push(const AuditLogEntry& entry);

    // Pops top AuditLogEntry. Time Complexity: O(1)
    bool pop(AuditLogEntry& outEntry);

    // Peeks top AuditLogEntry. Time Complexity: O(1)
    bool peek(AuditLogEntry& outEntry) const;

    bool isEmpty() const; // O(1)
    int size() const;     // O(1)
    void clear();         // O(N)

    // Exports entries from top (most recent) to bottom into a newly allocated
    // array (caller must `delete[] outLogs`). Returns count. Time: O(N)
    int exportAll(AuditLogEntry*& outLogs) const;
};

// ----------------------------------------------------------------------------
// BidHistory Coordinator
// Combines Doubly Linked List + BidUndoArrayStack + AuditLinkedListStack.
// ----------------------------------------------------------------------------
class BidHistory {
private:
    BidHistoryNode* head_;           // Oldest bid in Doubly Linked List
    BidHistoryNode* tail_;           // Newest bid in Doubly Linked List
    int totalBidCount_;              // Total nodes in Doubly Linked List
    int nextAuditLogId_;             // Auto-incrementing Audit Log ID

    BidUndoArrayStack undoStack_;    // Array-based Stack for retract/undo
    AuditLinkedListStack auditStack_;// Linked-List Stack for Admin audit trail

    // Appends a bid node at tail_ of the Doubly Linked List. Time: O(1)
    void appendToDoublyList(const Bid& bid);

    // Marks the matching bidId as retracted in the Doubly Linked List
    // (traversing backward from tail_ since recent bids are near the end).
    // Time Complexity: O(N) worst, O(1) for latest bid
    bool markBidRetractedInList(int bidId);

public:
    BidHistory();
    ~BidHistory();

    BidHistory(const BidHistory&) = delete;
    BidHistory& operator=(const BidHistory&) = delete;

    // Frees Doubly Linked List and clears both stacks. Time Complexity: O(N)
    void clear();

    // Records a newly placed bid into Doubly Linked List, ArrayStack (undo),
    // and optionally LinkedListStack (audit trail). Time Complexity: O(1) amortized
    void recordBid(const Bid& bid, bool logAudit = true);

    // Loads historical bid from FileStorage (adds to Doubly Linked List and,
    // if not retracted, pushes onto undoStack_). Time Complexity: O(1) amortized
    void loadSavedBid(const Bid& bid);

    // Loads saved audit entry from FileStorage onto auditStack_. Time: O(1)
    void loadSavedAuditLog(const AuditLogEntry& entry);

    // Retracts the bidder's most recent bid on itemId using BidUndoArrayStack,
    // flags it retracted in the Doubly Linked List, and logs "BID_RETRACTED"
    // to AuditLinkedListStack (Req 1.6 & Breakdown 4.2). Time Complexity: O(N)
    bool retractMostRecentBid(int bidderId,
                              int itemId,
                              Bid& outRetractedBid,
                              std::string* outError = nullptr);

    // Logs an administrative or dispute-resolution event onto AuditLinkedListStack
    // (Admin Req 3.4). Time Complexity: O(1)
    void recordAdminAuditEvent(int userId,
                               const std::string& username,
                               int itemId,
                               int bidId,
                               const std::string& action,
                               double amount,
                               const std::string& details);

    // --- Doubly Linked List Forward & Backward Traversals (Req 1.5, Breakdown 4.1) ---

    // Traverses head_ -> tail_ (oldest to newest) for a given itemId.
    // Allocates `outBids` (caller must `delete[] outBids`). Time: O(N)
    int getItemHistoryForward(int itemId, Bid*& outBids) const;

    // Traverses tail_ -> head_ (newest to oldest) for a given itemId.
    // Allocates `outBids` (caller must `delete[] outBids`). Time: O(N)
    int getItemHistoryBackward(int itemId, Bid*& outBids) const;

    // Returns personal bidding history for bidderId (newest first via tail_ -> head_).
    // Allocates `outBids` (caller must `delete[] outBids`). Time: O(N)
    int getUserBidHistory(int bidderId, Bid*& outBids) const;

    // --- Exports for Admin Inspection & FileStorage ---

    // Exports all bids chronologically (head_ -> tail_). Caller `delete[]`s. Time: O(N)
    int exportAllBids(Bid*& outBids) const;

    // Exports all audit logs (most recent first). Caller `delete[]`s. Time: O(N)
    int exportAllAuditLogs(AuditLogEntry*& outLogs) const;

    int getTotalBidCount() const; // O(1)
    int getAuditLogCount() const; // O(1)
};

#endif // BID_HISTORY_H
