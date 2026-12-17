#ifndef BIDDING_ENGINE_CPP
#define BIDDING_ENGINE_CPP

#include "Models.cpp"

// Singly Linked List Node kept sorted by highest bid amount.
struct BidNode {
    Bid data;
    BidNode* next;
    BidNode(Bid b) { data = b; next = NULL; }
};

class BiddingEngine {
public:
    int itemIds[MAX];
    BidNode* heads[MAX];
    int listCount;
    int nextBidId;

    BiddingEngine() {
        listCount = 0;
        nextBidId = 1;
        for (int i = 0; i < MAX; i++) { itemIds[i] = -1; heads[i] = NULL; }
    }

    int findList(int itemId, bool createIfMissing) {
        for (int i = 0; i < listCount; i++) {
            if (itemIds[i] == itemId) return i;
        }
        if (!createIfMissing || listCount >= MAX) return -1;
        itemIds[listCount] = itemId;
        heads[listCount] = NULL;
        return listCount++;
    }

    // Insert bid in descending order so head is always the highest bid.
    void insertBid(int itemId, Bid b) {
        if (b.id >= nextBidId) nextBidId = b.id + 1;
        int idx = findList(itemId, true);
        if (idx < 0) return;

        BidNode* node = new BidNode(b);
        if (heads[idx] == NULL || b.amount > heads[idx]->data.amount) {
            node->next = heads[idx];
            heads[idx] = node;
        } else {
            BidNode* cur = heads[idx];
            while (cur->next != NULL && cur->next->data.amount >= b.amount) cur = cur->next;
            node->next = cur->next;
            cur->next = node;
        }
    }

    void syncItem(AuctionItem& item) {
        int idx = findList(item.id, false);
        if (idx < 0 || heads[idx] == NULL) {
            item.highestBid = 0;
            item.leaderId = -1;
            item.leaderName = "None";
            item.bidCount = 0;
            return;
        }
        item.highestBid = heads[idx]->data.amount;
        item.leaderId = heads[idx]->data.bidderId;
        item.leaderName = heads[idx]->data.bidderName;
        int c = 0;
        for (BidNode* cur = heads[idx]; cur != NULL; cur = cur->next) c++;
        item.bidCount = c;
    }

    bool placeBid(AuctionItem& item, User& bidder, double amount, Bid& outBid, int& prevLeaderId) {
        prevLeaderId = -1;
        if (item.status != AUCTION_ACTIVE || bidder.id == item.sellerId) return false;
        if (item.bidCount == 0 && amount < item.basePrice) return false;
        if (item.bidCount > 0 && amount <= item.highestBid) return false;

        if (item.bidCount > 0 && item.leaderId != bidder.id) prevLeaderId = item.leaderId;

        Bid b;
        b.id = nextBidId++;
        b.itemId = item.id;
        b.bidderId = bidder.id;
        b.bidderName = bidder.username;
        b.amount = amount;
        b.timestamp = nowTime();
        b.retracted = false;

        insertBid(item.id, b);
        syncItem(item);
        outBid = b;
        return true;
    }

    bool removeBid(AuctionItem& item, int bidId) {
        int idx = findList(item.id, false);
        if (idx < 0) return false;
        BidNode* prev = NULL;
        BidNode* cur = heads[idx];
        while (cur != NULL) {
            if (cur->data.id == bidId) {
                if (prev == NULL) heads[idx] = cur->next;
                else prev->next = cur->next;
                delete cur;
                syncItem(item);
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    bool extractWinner(int itemId, Bid& outBid) {
        int idx = findList(itemId, false);
        if (idx < 0 || heads[idx] == NULL) return false;
        BidNode* top = heads[idx];
        outBid = top->data;
        heads[idx] = top->next;
        delete top;
        return true;
    }
};

#endif
