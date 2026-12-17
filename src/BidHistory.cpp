#ifndef BID_HISTORY_CPP
#define BID_HISTORY_CPP

#include "Models.cpp"

// Doubly Linked List Node 
struct BidHistoryNode {
    Bid data;
    BidHistoryNode* prev;
    BidHistoryNode* next;
    BidHistoryNode(Bid b) { data = b; prev = NULL; next = NULL; }
};

// Linked-List Stack Node for Audit Trail 
struct AuditNode {
    AuditEntry data;
    AuditNode* next;
    AuditNode(AuditEntry e, AuditNode* n) { data = e; next = n; }
};

class BidHistory {
public:
    BidHistoryNode* head;
    BidHistoryNode* tail;
    Bid undoStack[MAX];
    int undoTop;
    AuditNode* auditTop;
    int nextAuditId;

    BidHistory() {
        head = NULL; tail = NULL;
        undoTop = -1;
        auditTop = NULL;
        nextAuditId = 1;
    }

    void recordBid(Bid b, bool addAudit = true) {
        BidHistoryNode* node = new BidHistoryNode(b);
        if (tail == NULL) { head = tail = node; }
        else { node->prev = tail; tail->next = node; tail = node; }

        if (!b.retracted && undoTop + 1 < MAX) undoStack[++undoTop] = b;
        if (addAudit) logAudit(b.bidderName, b.itemId, "BID_PLACED", b.amount);
    }

    void logAudit(string username, int itemId, string action, double amount) {
        AuditEntry e;
        e.id = nextAuditId++;
        e.username = username;
        e.itemId = itemId;
        e.action = action;
        e.amount = amount;
        auditTop = new AuditNode(e, auditTop);
    }

    // Pop into temp stack to remove user's latest bid, then restore.
    bool retractLastBid(int userId, int itemId, Bid& outBid) {
        Bid temp[MAX];
        int tTop = -1;
        bool found = false;

        while (undoTop >= 0) {
            Bid cur = undoStack[undoTop--];
            if (!found && cur.bidderId == userId && cur.itemId == itemId && !cur.retracted) {
                outBid = cur;
                found = true;
                break;
            }
            temp[++tTop] = cur;
        }
        while (tTop >= 0) undoStack[++undoTop] = temp[tTop--];
        if (!found) return false;

        for (BidHistoryNode* cur = tail; cur != NULL; cur = cur->prev) {
            if (cur->data.id == outBid.id) { cur->data.retracted = true; break; }
        }
        outBid.retracted = true;
        logAudit(outBid.bidderName, outBid.itemId, "BID_RETRACTED", outBid.amount);
        return true;
    }

    void printItemHistory(int itemId, bool reverse) {
        int shown = 0;
        BidHistoryNode* cur = reverse ? tail : head;
        while (cur != NULL) {
            if (cur->data.itemId == itemId) {
                cout << "Bid #" << cur->data.id << " | @" << cur->data.bidderName
                     << " | PKR " << formatMoney(cur->data.amount)
                     << " | " << (cur->data.retracted ? "RETRACTED" : "ACTIVE") << endl;
                shown++;
            }
            cur = reverse ? cur->prev : cur->next;
        }
        if (shown == 0) cout << "(No bids found.)" << endl;
    }

    void printUserHistory(int userId) {
        int shown = 0;
        for (BidHistoryNode* cur = tail; cur != NULL; cur = cur->prev) {
            if (cur->data.bidderId == userId) {
                cout << "Bid #" << cur->data.id << " | Item #" << cur->data.itemId
                     << " | PKR " << formatMoney(cur->data.amount)
                     << " | " << (cur->data.retracted ? "RETRACTED" : "ACTIVE") << endl;
                shown++;
            }
        }
        if (shown == 0) cout << "(No bids found.)" << endl;
    }

    void printAuditLogs() {
        if (auditTop == NULL) { cout << "(Audit trail empty.)" << endl; return; }
        int shown = 0;
        for (AuditNode* cur = auditTop; cur != NULL && shown < 20; cur = cur->next, shown++) {
            cout << "[#" << cur->data.id << "] " << cur->data.action
                 << " | @" << cur->data.username << " | Item #" << cur->data.itemId
                 << " | PKR " << formatMoney(cur->data.amount) << endl;
        }
    }
};

#endif
