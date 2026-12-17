#ifndef BID_HISTORY_H
#define BID_HISTORY_H

#include "Models.h"
#include <string>

struct BidHistoryNode {
    Bid data;
    BidHistoryNode* prev;
    BidHistoryNode* next;

    BidHistoryNode(const Bid& bid) : data(bid), prev(nullptr), next(nullptr) {}
};

struct AuditStackNode {
    AuditLogEntry data;
    AuditStackNode* next;

    AuditStackNode(const AuditLogEntry& entry, AuditStackNode* nextNode = nullptr)
        : data(entry), next(nextNode) {}
};

// Array-based Stack: supports undoing/retracting recent bids.
class BidUndoArrayStack {
private:
    Bid* data_;
    int topIndex_;
    int capacity_;

    void resize(int newCapacity);

public:
    BidUndoArrayStack(int initialCapacity = 32);
    ~BidUndoArrayStack();

    void push(const Bid& bid);
    bool pop(Bid& outBid);
    bool popLatestForUserAndItem(int bidderId, int itemId, Bid& outBid);
    void clear() { topIndex_ = -1; }
};

// Linked-List Stack: LIFO audit log (newest entry on top).
class AuditLinkedListStack {
private:
    AuditStackNode* top_;
    int count_;

public:
    AuditLinkedListStack() : top_(nullptr), count_(0) {}
    ~AuditLinkedListStack() { clear(); }

    void push(const AuditLogEntry& entry);
    void clear();
    int size() const { return count_; }
    int exportAll(AuditLogEntry*& outLogs) const;
};

// Doubly Linked List for chronological bids + Undo Array Stack + Audit Linked-List Stack.
class BidHistory {
private:
    BidHistoryNode* head_;
    BidHistoryNode* tail_;
    int totalBidCount_;
    int nextAuditLogId_;
    BidUndoArrayStack undoStack_;
    AuditLinkedListStack auditStack_;

    void appendToDoublyList(const Bid& bid);

public:
    BidHistory() : head_(nullptr), tail_(nullptr), totalBidCount_(0), nextAuditLogId_(1) {}
    ~BidHistory() { clear(); }

    void clear();
    void recordBid(const Bid& bid, bool logAudit = true);
    void loadSavedBid(const Bid& bid);
    void loadSavedAuditLog(const AuditLogEntry& entry);

    bool retractMostRecentBid(int bidderId, int itemId, Bid& outRetractedBid, std::string* outError = nullptr);
    void recordAdminAuditEvent(int userId, const std::string& username, int itemId, int bidId,
                               const std::string& action, double amount, const std::string& details);

    int getItemHistoryForward(int itemId, Bid*& outBids) const;
    int getItemHistoryBackward(int itemId, Bid*& outBids) const;
    int getUserBidHistory(int bidderId, Bid*& outBids) const;
    int exportAllBids(Bid*& outBids) const;
    int exportAllAuditLogs(AuditLogEntry*& outLogs) const { return auditStack_.exportAll(outLogs); }

    int getTotalBidCount() const { return totalBidCount_; }
    int getAuditLogCount() const { return auditStack_.size(); }
};

#endif
