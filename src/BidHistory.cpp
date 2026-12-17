#include "BidHistory.h"

using namespace std;

BidUndoArrayStack::BidUndoArrayStack(int initialCapacity)
    : topIndex_(-1), capacity_(initialCapacity > 0 ? initialCapacity : 32) {
    data_ = new Bid[capacity_];
}

BidUndoArrayStack::~BidUndoArrayStack() {
    delete[] data_;
}

void BidUndoArrayStack::resize(int newCapacity) {
    Bid* buf = new Bid[newCapacity];
    for (int i = 0; i <= topIndex_; i++) buf[i] = data_[i];
    delete[] data_;
    data_ = buf;
    capacity_ = newCapacity;
}

void BidUndoArrayStack::push(const Bid& bid) {
    if (topIndex_ + 1 >= capacity_) resize(capacity_ * 2);
    data_[++topIndex_] = bid;
}

bool BidUndoArrayStack::pop(Bid& outBid) {
    if (topIndex_ < 0) return false;
    outBid = data_[topIndex_--];
    return true;
}

// Pop into a temporary stack until we find the latest matching bid, then restore.
bool BidUndoArrayStack::popLatestForUserAndItem(int bidderId, int itemId, Bid& outBid) {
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

void AuditLinkedListStack::push(const AuditLogEntry& entry) {
    top_ = new AuditStackNode(entry, top_);
    count_++;
}

void AuditLinkedListStack::clear() {
    while (top_) {
        AuditStackNode* next = top_->next;
        delete top_;
        top_ = next;
    }
    count_ = 0;
}

int AuditLinkedListStack::exportAll(AuditLogEntry*& outLogs) const {
    if (count_ <= 0) { outLogs = nullptr; return 0; }
    outLogs = new AuditLogEntry[count_];
    int n = 0;
    for (AuditStackNode* cur = top_; cur; cur = cur->next) outLogs[n++] = cur->data;
    return n;
}

void BidHistory::appendToDoublyList(const Bid& bid) {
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

void BidHistory::clear() {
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

void BidHistory::recordBid(const Bid& bid, bool logAudit) {
    appendToDoublyList(bid);
    if (!bid.isRetracted) undoStack_.push(bid);
    if (logAudit) {
        auditStack_.push(AuditLogEntry{nextAuditLogId_++, bid.bidId, bid.itemId, bid.bidderId,
                                       bid.bidderUsername, "BID_PLACED", bid.amount,
                                       bid.timestamp, "Live bid recorded"});
    }
}

void BidHistory::loadSavedBid(const Bid& bid) {
    appendToDoublyList(bid);
    if (!bid.isRetracted) undoStack_.push(bid);
}

void BidHistory::loadSavedAuditLog(const AuditLogEntry& entry) {
    auditStack_.push(entry);
    if (entry.logId >= nextAuditLogId_) nextAuditLogId_ = entry.logId + 1;
}

bool BidHistory::retractMostRecentBid(int bidderId, int itemId, Bid& outRetractedBid, string* outError) {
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

void BidHistory::recordAdminAuditEvent(int userId, const string& username, int itemId, int bidId,
                                       const string& action, double amount, const string& details) {
    auditStack_.push(AuditLogEntry{nextAuditLogId_++, bidId, itemId, userId, username,
                                   action, amount, getCurrentTimestamp(), details});
}

// Doubly linked list forward traversal (head -> tail).
int BidHistory::getItemHistoryForward(int itemId, Bid*& outBids) const {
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
int BidHistory::getItemHistoryBackward(int itemId, Bid*& outBids) const {
    if (totalBidCount_ <= 0) { outBids = nullptr; return 0; }
    outBids = new Bid[totalBidCount_];
    int n = 0;
    for (BidHistoryNode* cur = tail_; cur; cur = cur->prev) {
        if (cur->data.itemId == itemId) outBids[n++] = cur->data;
    }
    if (n == 0) { delete[] outBids; outBids = nullptr; }
    return n;
}

int BidHistory::getUserBidHistory(int bidderId, Bid*& outBids) const {
    if (totalBidCount_ <= 0) { outBids = nullptr; return 0; }
    outBids = new Bid[totalBidCount_];
    int n = 0;
    for (BidHistoryNode* cur = tail_; cur; cur = cur->prev) {
        if (cur->data.bidderId == bidderId) outBids[n++] = cur->data;
    }
    if (n == 0) { delete[] outBids; outBids = nullptr; }
    return n;
}

int BidHistory::exportAllBids(Bid*& outBids) const {
    if (totalBidCount_ <= 0) { outBids = nullptr; return 0; }
    outBids = new Bid[totalBidCount_];
    int n = 0;
    for (BidHistoryNode* cur = head_; cur; cur = cur->next) outBids[n++] = cur->data;
    return n;
}
