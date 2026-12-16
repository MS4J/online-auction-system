#include "BidHistory.h"

using namespace std;

BidUndoArrayStack::BidUndoArrayStack(int initialCapacity)
    : data_(nullptr),
      topIndex_(-1),
      capacity_(initialCapacity > 0 ? initialCapacity : 32) {
    data_ = new Bid[capacity_];
}

BidUndoArrayStack::~BidUndoArrayStack() {
    delete[] data_;
    data_ = nullptr;
    topIndex_ = -1;
    capacity_ = 0;
}

void BidUndoArrayStack::resize(int newCapacity) {
    if (newCapacity <= capacity_) {
        return;
    }
    Bid* newBuffer = new Bid[newCapacity];
    for (int i = 0; i <= topIndex_; i++) {
        newBuffer[i] = data_[i];
    }
    delete[] data_;
    data_ = newBuffer;
    capacity_ = newCapacity;
}

void BidUndoArrayStack::push(const Bid& bid) {
    if (topIndex_ + 1 >= capacity_) {
        resize(capacity_ * 2);
    }
    data_[++topIndex_] = bid;
}

bool BidUndoArrayStack::pop(Bid& outBid) {
    if (isEmpty()) {
        return false;
    }
    outBid = data_[topIndex_--];
    return true;
}

bool BidUndoArrayStack::peek(Bid& outBid) const {
    if (isEmpty()) {
        return false;
    }
    outBid = data_[topIndex_];
    return true;
}

bool BidUndoArrayStack::popLatestForUserAndItem(int bidderId,
                                                int itemId,
                                                Bid& outBid) {
    if (isEmpty()) {
        return false;
    }

    // Use a temporary stack to find the user's latest active bid on this item.
    BidUndoArrayStack tempStack(size());
    bool found = false;
    Bid current;

    while (pop(current)) {
        if (!found &&
            current.bidderId == bidderId &&
            current.itemId == itemId &&
            !current.isRetracted) {
            outBid = current;
            found = true;
            break;
        }
        tempStack.push(current);
    }

    // Put newer bids back on the stack in their original order.
    while (tempStack.pop(current)) {
        push(current);
    }

    return found;
}

bool BidUndoArrayStack::isEmpty() const {
    return topIndex_ < 0;
}

int BidUndoArrayStack::size() const {
    return topIndex_ + 1;
}

void BidUndoArrayStack::clear() {
    topIndex_ = -1;
}

AuditLinkedListStack::AuditLinkedListStack()
    : top_(nullptr),
      count_(0) {}

AuditLinkedListStack::~AuditLinkedListStack() {
    clear();
}

void AuditLinkedListStack::push(const AuditLogEntry& entry) {
    AuditStackNode* node = new AuditStackNode(entry, top_);
    top_ = node;
    count_++;
}

bool AuditLinkedListStack::pop(AuditLogEntry& outEntry) {
    if (top_ == nullptr) {
        return false;
    }
    AuditStackNode* removed = top_;
    outEntry = removed->data;
    top_ = removed->next;
    delete removed;
    count_--;
    return true;
}

bool AuditLinkedListStack::peek(AuditLogEntry& outEntry) const {
    if (top_ == nullptr) {
        return false;
    }
    outEntry = top_->data;
    return true;
}

bool AuditLinkedListStack::isEmpty() const {
    return top_ == nullptr;
}

int AuditLinkedListStack::size() const {
    return count_;
}

void AuditLinkedListStack::clear() {
    AuditStackNode* current = top_;
    while (current != nullptr) {
        AuditStackNode* nextNode = current->next;
        delete current;
        current = nextNode;
    }
    top_ = nullptr;
    count_ = 0;
}

int AuditLinkedListStack::exportAll(AuditLogEntry*& outLogs) const {
    if (count_ <= 0) {
        outLogs = nullptr;
        return 0;
    }

    outLogs = new AuditLogEntry[count_];
    int writeIdx = 0;
    const AuditStackNode* current = top_;
    while (current != nullptr && writeIdx < count_) {
        outLogs[writeIdx++] = current->data;
        current = current->next;
    }
    return writeIdx;
}

BidHistory::BidHistory()
    : head_(nullptr),
      tail_(nullptr),
      totalBidCount_(0),
      nextAuditLogId_(1) {}

BidHistory::~BidHistory() {
    clear();
}

void BidHistory::appendToDoublyList(const Bid& bid) {
    BidHistoryNode* node = new BidHistoryNode(bid);
    if (tail_ == nullptr) {
        head_ = node;
        tail_ = node;
    } else {
        node->prev = tail_;
        tail_->next = node;
        tail_ = node;
    }
    totalBidCount_++;
}

bool BidHistory::markBidRetractedInList(int bidId) {
    // Search from the tail since retracted bids are usually recent.
    BidHistoryNode* current = tail_;
    while (current != nullptr) {
        if (current->data.bidId == bidId) {
            current->data.isRetracted = true;
            return true;
        }
        current = current->prev;
    }
    return false;
}

void BidHistory::clear() {
    BidHistoryNode* current = head_;
    while (current != nullptr) {
        BidHistoryNode* nextNode = current->next;
        delete current;
        current = nextNode;
    }
    head_ = nullptr;
    tail_ = nullptr;
    totalBidCount_ = 0;
    nextAuditLogId_ = 1;
    undoStack_.clear();
    auditStack_.clear();
}

void BidHistory::recordBid(const Bid& bid, bool logAudit) {
    appendToDoublyList(bid);
    if (!bid.isRetracted) {
        undoStack_.push(bid);
    }
    if (logAudit) {
        AuditLogEntry entry(nextAuditLogId_++,
                            bid.bidId,
                            bid.itemId,
                            bid.bidderId,
                            bid.bidderUsername,
                            "BID_PLACED",
                            bid.amount,
                            bid.timestamp,
                            "Live bid recorded");
        auditStack_.push(entry);
    }
}

void BidHistory::loadSavedBid(const Bid& bid) {
    appendToDoublyList(bid);
    if (!bid.isRetracted) {
        undoStack_.push(bid);
    }
}

void BidHistory::loadSavedAuditLog(const AuditLogEntry& entry) {
    auditStack_.push(entry);
    if (entry.logId >= nextAuditLogId_) {
        nextAuditLogId_ = entry.logId + 1;
    }
}

bool BidHistory::retractMostRecentBid(int bidderId,
                                      int itemId,
                                      Bid& outRetractedBid,
                                      string* outError) {
    if (!undoStack_.popLatestForUserAndItem(bidderId, itemId, outRetractedBid)) {
        if (outError != nullptr) {
            *outError = "No active bid found for your account on item #" + to_string(itemId) + ".";
        }
        return false;
    }

    markBidRetractedInList(outRetractedBid.bidId);
    outRetractedBid.isRetracted = true;

    AuditLogEntry auditEntry(nextAuditLogId_++,
                             outRetractedBid.bidId,
                             outRetractedBid.itemId,
                             outRetractedBid.bidderId,
                             outRetractedBid.bidderUsername,
                             "BID_RETRACTED",
                             outRetractedBid.amount,
                             getCurrentTimestamp(),
                             "Bidder retracted most recent bid via Undo Stack");
    auditStack_.push(auditEntry);
    return true;
}

void BidHistory::recordAdminAuditEvent(int userId,
                                       const string& username,
                                       int itemId,
                                       int bidId,
                                       const string& action,
                                       double amount,
                                       const string& details) {
    AuditLogEntry entry(nextAuditLogId_++,
                        bidId,
                        itemId,
                        userId,
                        username,
                        action,
                        amount,
                        getCurrentTimestamp(),
                        details);
    auditStack_.push(entry);
}

int BidHistory::getItemHistoryForward(int itemId, Bid*& outBids) const {
    int matchCount = 0;
    for (const BidHistoryNode* cur = head_; cur != nullptr; cur = cur->next) {
        if (cur->data.itemId == itemId) {
            matchCount++;
        }
    }
    if (matchCount == 0) {
        outBids = nullptr;
        return 0;
    }

    outBids = new Bid[matchCount];
    int writeIdx = 0;
    for (const BidHistoryNode* cur = head_; cur != nullptr; cur = cur->next) {
        if (cur->data.itemId == itemId) {
            outBids[writeIdx++] = cur->data;
        }
    }
    return writeIdx;
}

int BidHistory::getItemHistoryBackward(int itemId, Bid*& outBids) const {
    int matchCount = 0;
    for (const BidHistoryNode* cur = tail_; cur != nullptr; cur = cur->prev) {
        if (cur->data.itemId == itemId) {
            matchCount++;
        }
    }
    if (matchCount == 0) {
        outBids = nullptr;
        return 0;
    }

    outBids = new Bid[matchCount];
    int writeIdx = 0;
    for (const BidHistoryNode* cur = tail_; cur != nullptr; cur = cur->prev) {
        if (cur->data.itemId == itemId) {
            outBids[writeIdx++] = cur->data;
        }
    }
    return writeIdx;
}

int BidHistory::getUserBidHistory(int bidderId, Bid*& outBids) const {
    int matchCount = 0;
    for (const BidHistoryNode* cur = tail_; cur != nullptr; cur = cur->prev) {
        if (cur->data.bidderId == bidderId) {
            matchCount++;
        }
    }
    if (matchCount == 0) {
        outBids = nullptr;
        return 0;
    }

    outBids = new Bid[matchCount];
    int writeIdx = 0;
    for (const BidHistoryNode* cur = tail_; cur != nullptr; cur = cur->prev) {
        if (cur->data.bidderId == bidderId) {
            outBids[writeIdx++] = cur->data;
        }
    }
    return writeIdx;
}

int BidHistory::exportAllBids(Bid*& outBids) const {
    if (totalBidCount_ <= 0) {
        outBids = nullptr;
        return 0;
    }

    outBids = new Bid[totalBidCount_];
    int writeIdx = 0;
    for (const BidHistoryNode* cur = head_; cur != nullptr && writeIdx < totalBidCount_; cur = cur->next) {
        outBids[writeIdx++] = cur->data;
    }
    return writeIdx;
}

int BidHistory::exportAllAuditLogs(AuditLogEntry*& outLogs) const {
    return auditStack_.exportAll(outLogs);
}

int BidHistory::getTotalBidCount() const {
    return totalBidCount_;
}

int BidHistory::getAuditLogCount() const {
    return auditStack_.size();
}