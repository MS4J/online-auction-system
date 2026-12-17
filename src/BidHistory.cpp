#ifndef BID_HISTORY_CPP
#define BID_HISTORY_CPP

#include "Models.cpp"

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

public:
    BidUndoArrayStack(int initialCapacity = 32)
        : topIndex_(-1), capacity_(initialCapacity > 0 ? initialCapacity : 32) {
        data_ = new Bid[capacity_];
    }

    ~BidUndoArrayStack() { delete[] data_; }

    void push(const Bid& bid) {
        if (topIndex_ + 1 >= capacity_) growArray(data_, topIndex_ + 1, capacity_);
        data_[++topIndex_] = bid;
    }

    bool pop(Bid& outBid) {
        if (topIndex_ < 0) return false;
        outBid = data_[topIndex_--];
        return true;
    }

    // Pop into a temporary stack until we find the latest matching bid, then restore.
    bool popLatestForUserAndItem(int bidderId, int itemId, Bid& outBid) {
        if (topIndex_ < 0) return false;
        BidUndoArrayStack temp(topIndex_ + 1);
        bool found = false;
        Bid cur;
        while (pop(cur)) {
            if (!found && cur.bidderId == bidderId && cur.itemId == itemId && !cur.isRetracted) {
                outBid = cur;
                found = true;
                break;
            }
            temp.push(cur);
        }
        while (temp.pop(cur)) push(cur);
        return found;
    }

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

    void push(const AuditLogEntry& entry) {
        top_ = new AuditStackNode(entry, top_);
        count_++;
    }

    void clear() {
        while (top_) {
            AuditStackNode* next = top_->next;
            delete top_;
            top_ = next;
        }
        count_ = 0;
    }

    int size() const { return count_; }

    int exportAll(AuditLogEntry*& outLogs) const {
        if (count_ <= 0) { outLogs = nullptr; return 0; }
        outLogs = new AuditLogEntry[count_];
        int n = 0;
        for (AuditStackNode* cur = top_; cur; cur = cur->next) outLogs[n++] = cur->data;
        return n;
    }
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

    void appendToDoublyList(const Bid& bid) {
        BidHistoryNode* node = new BidHistoryNode(bid);
        if (!tail_) {
            head_ = tail_ = node;
        } else {
            node->prev = tail_;
            tail_->next = node;
            tail_ = node;
        }
        totalBidCount_++;
    }

public:
    BidHistory() : head_(nullptr), tail_(nullptr), totalBidCount_(0), nextAuditLogId_(1) {}
    ~BidHistory() { clear(); }

    void clear() {
        while (head_) {
            BidHistoryNode* next = head_->next;
            delete head_;
            head_ = next;
        }
        tail_ = nullptr;
        totalBidCount_ = 0;
        nextAuditLogId_ = 1;
        undoStack_.clear();
        auditStack_.clear();
    }

    void recordBid(const Bid& bid, bool logAudit = true) {
        appendToDoublyList(bid);
        if (!bid.isRetracted) undoStack_.push(bid);
        if (logAudit) {
            auditStack_.push(AuditLogEntry{nextAuditLogId_++, bid.bidId, bid.itemId, bid.bidderId,
                                           bid.bidderUsername, "BID_PLACED", bid.amount,
                                           bid.timestamp, "Live bid recorded"});
        }
    }

    void loadSavedBid(const Bid& bid) {
        appendToDoublyList(bid);
        if (!bid.isRetracted) undoStack_.push(bid);
    }

    void loadSavedAuditLog(const AuditLogEntry& entry) {
        auditStack_.push(entry);
        if (entry.logId >= nextAuditLogId_) nextAuditLogId_ = entry.logId + 1;
    }

    bool retractMostRecentBid(int bidderId, int itemId, Bid& outRetractedBid, string* outError = nullptr) {
        if (!undoStack_.popLatestForUserAndItem(bidderId, itemId, outRetractedBid)) {
            return failMsg(outError, "No active bid found for your account on item #" + to_string(itemId) + ".");
        }

        for (BidHistoryNode* cur = tail_; cur; cur = cur->prev) {
            if (cur->data.bidId == outRetractedBid.bidId) {
                cur->data.isRetracted = true;
                break;
            }
        }
        outRetractedBid.isRetracted = true;

        auditStack_.push(AuditLogEntry{nextAuditLogId_++, outRetractedBid.bidId, outRetractedBid.itemId,
                                       outRetractedBid.bidderId, outRetractedBid.bidderUsername,
                                       "BID_RETRACTED", outRetractedBid.amount, getCurrentTimestamp(),
                                       "Bidder retracted most recent bid via Undo Stack"});
        return true;
    }

    void recordAdminAuditEvent(int userId, const string& username, int itemId, int bidId,
                               const string& action, double amount, const string& details) {
        auditStack_.push(AuditLogEntry{nextAuditLogId_++, bidId, itemId, userId, username,
                                       action, amount, getCurrentTimestamp(), details});
    }

    // Doubly linked list forward traversal (head -> tail).
    int getItemHistoryForward(int itemId, Bid*& outBids) const {
        if (totalBidCount_ <= 0) { outBids = nullptr; return 0; }
        outBids = new Bid[totalBidCount_];
        int n = 0;
        for (BidHistoryNode* cur = head_; cur; cur = cur->next) {
            if (cur->data.itemId == itemId) outBids[n++] = cur->data;
        }
        if (n == 0) { delete[] outBids; outBids = nullptr; }
        return n;
    }

    // Doubly linked list reverse traversal (tail -> head).
    int getItemHistoryBackward(int itemId, Bid*& outBids) const {
        if (totalBidCount_ <= 0) { outBids = nullptr; return 0; }
        outBids = new Bid[totalBidCount_];
        int n = 0;
        for (BidHistoryNode* cur = tail_; cur; cur = cur->prev) {
            if (cur->data.itemId == itemId) outBids[n++] = cur->data;
        }
        if (n == 0) { delete[] outBids; outBids = nullptr; }
        return n;
    }

    int getUserBidHistory(int bidderId, Bid*& outBids) const {
        if (totalBidCount_ <= 0) { outBids = nullptr; return 0; }
        outBids = new Bid[totalBidCount_];
        int n = 0;
        for (BidHistoryNode* cur = tail_; cur; cur = cur->prev) {
            if (cur->data.bidderId == bidderId) outBids[n++] = cur->data;
        }
        if (n == 0) { delete[] outBids; outBids = nullptr; }
        return n;
    }

    int exportAllBids(Bid*& outBids) const {
        if (totalBidCount_ <= 0) { outBids = nullptr; return 0; }
        outBids = new Bid[totalBidCount_];
        int n = 0;
        for (BidHistoryNode* cur = head_; cur; cur = cur->next) outBids[n++] = cur->data;
        return n;
    }

    int exportAllAuditLogs(AuditLogEntry*& outLogs) const { return auditStack_.exportAll(outLogs); }
    int getTotalBidCount() const { return totalBidCount_; }
    int getAuditLogCount() const { return auditStack_.size(); }
};

#endif
