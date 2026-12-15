#ifndef BID_HISTORY_H
#define BID_HISTORY_H

#include "Models.h"
#include <string>

struct BidHistoryNode {
    Bid data;
    BidHistoryNode* prev;
    BidHistoryNode* next;

    explicit BidHistoryNode(const Bid& bid)
        : data(bid), prev(nullptr), next(nullptr) {}
};

struct AuditStackNode {
    AuditLogEntry data;
    AuditStackNode* next;

    explicit AuditStackNode(const AuditLogEntry& entry, AuditStackNode* nextNode = nullptr)
        : data(entry), next(nextNode) {}
};

// Array-based stack for undoing recent bids.
class BidUndoArrayStack {
private:
    Bid* data_;
    int topIndex_;
    int capacity_;

    void resize(int newCapacity);

public:
    explicit BidUndoArrayStack(int initialCapacity = 32);
    ~BidUndoArrayStack();

    BidUndoArrayStack(const BidUndoArrayStack&) = delete;
    BidUndoArrayStack& operator=(const BidUndoArrayStack&) = delete;

    void push(const Bid& bid);
    bool pop(Bid& outBid);
    bool peek(Bid& outBid) const;
    bool popLatestForUserAndItem(int bidderId, int itemId, Bid& outBid);

    bool isEmpty() const;
    int size() const;
    void clear();
};

// Linked-list stack storing audit logs with the newest entry on top.
class AuditLinkedListStack {
private:
    AuditStackNode* top_;
    int count_;

public:
    AuditLinkedListStack();
    ~AuditLinkedListStack();

    AuditLinkedListStack(const AuditLinkedListStack&) = delete;
    AuditLinkedListStack& operator=(const AuditLinkedListStack&) = delete;

    void push(const AuditLogEntry& entry);
    bool pop(AuditLogEntry& outEntry);
    bool peek(AuditLogEntry& outEntry) const;

    bool isEmpty() const;
    int size() const;
    void clear();

    int exportAll(AuditLogEntry*& outLogs) const;
};

// Keeps chronological bid history (doubly linked list) plus undo and audit stacks.
class BidHistory {
private:
    BidHistoryNode* head_;
    BidHistoryNode* tail_;
    int totalBidCount_;
    int nextAuditLogId_;

    BidUndoArrayStack undoStack_;
    AuditLinkedListStack auditStack_;

    void appendToDoublyList(const Bid& bid);
    bool markBidRetractedInList(int bidId);

public:
    BidHistory();
    ~BidHistory();

    BidHistory(const BidHistory&) = delete;
    BidHistory& operator=(const BidHistory&) = delete;

    void clear();
    void recordBid(const Bid& bid, bool logAudit = true);
    void loadSavedBid(const Bid& bid);
    void loadSavedAuditLog(const AuditLogEntry& entry);

    bool retractMostRecentBid(int bidderId,
                              int itemId,
                              Bid& outRetractedBid,
                              std::string* outError = nullptr);

    void recordAdminAuditEvent(int userId,
                               const std::string& username,
                               int itemId,
                               int bidId,
                               const std::string& action,
                               double amount,
                               const std::string& details);

    // Caller must free returned arrays with delete[].
    int getItemHistoryForward(int itemId, Bid*& outBids) const;
    int getItemHistoryBackward(int itemId, Bid*& outBids) const;
    int getUserBidHistory(int bidderId, Bid*& outBids) const;
    int exportAllBids(Bid*& outBids) const;
    int exportAllAuditLogs(AuditLogEntry*& outLogs) const;

    int getTotalBidCount() const;
    int getAuditLogCount() const;
};

#endif
