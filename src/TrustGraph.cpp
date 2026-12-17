#ifndef TRUST_GRAPH_CPP
#define TRUST_GRAPH_CPP

#include "Models.cpp"

struct TrustEdgeNode {
    int neighborUserId;
    int successfulDeals;
    int disputedDeals;
    double totalVolume;
    TrustEdgeNode* next;

    TrustEdgeNode(int id, int ok, int disp, double vol, TrustEdgeNode* n = nullptr)
        : neighborUserId(id), successfulDeals(ok), disputedDeals(disp), totalVolume(vol), next(n) {}
};

struct UserGraphVertex {
    int userId = -1;
    TrustEdgeNode* adjHead = nullptr;
};

struct CoBidEdgeNode {
    int neighborItemId;
    int weight;
    CoBidEdgeNode* next;

    CoBidEdgeNode(int id, int w, CoBidEdgeNode* n = nullptr)
        : neighborItemId(id), weight(w), next(n) {}
};

struct ItemGraphVertex {
    int itemId = -1;
    CoBidEdgeNode* adjHead = nullptr;
};

// Adjacency-List Graphs: user trust network (DFS) and co-bidding recommendations (BFS).
class TrustGraph {
private:
    UserGraphVertex* userVertices_;
    int userVertexCount_;
    int userVertexCapacity_;

    ItemGraphVertex* itemVertices_;
    int itemVertexCount_;
    int itemVertexCapacity_;

    int findUserIndex(int userId) const {
        for (int i = 0; i < userVertexCount_; i++) {
            if (userVertices_[i].userId == userId) return i;
        }
        return -1;
    }

    int getOrCreateUserIndex(int userId) {
        int idx = findUserIndex(userId);
        if (idx >= 0) return idx;
        if (userVertexCount_ >= userVertexCapacity_) growArray(userVertices_, userVertexCount_, userVertexCapacity_);
        userVertices_[userVertexCount_] = UserGraphVertex{userId, nullptr};
        return userVertexCount_++;
    }

    int findItemIndex(int itemId) const {
        for (int i = 0; i < itemVertexCount_; i++) {
            if (itemVertices_[i].itemId == itemId) return i;
        }
        return -1;
    }

    int getOrCreateItemIndex(int itemId) {
        int idx = findItemIndex(itemId);
        if (idx >= 0) return idx;
        if (itemVertexCount_ >= itemVertexCapacity_) growArray(itemVertices_, itemVertexCount_, itemVertexCapacity_);
        itemVertices_[itemVertexCount_] = ItemGraphVertex{itemId, nullptr};
        return itemVertexCount_++;
    }

    void upsertUserEdge(int fromId, int toId, double amount, bool isDisputed) {
        int fromIdx = getOrCreateUserIndex(fromId);
        getOrCreateUserIndex(toId);
        for (TrustEdgeNode* cur = userVertices_[fromIdx].adjHead; cur; cur = cur->next) {
            if (cur->neighborUserId == toId) {
                if (isDisputed) cur->disputedDeals++;
                else cur->successfulDeals++;
                cur->totalVolume += amount;
                return;
            }
        }
        userVertices_[fromIdx].adjHead = new TrustEdgeNode(
            toId, isDisputed ? 0 : 1, isDisputed ? 1 : 0, amount, userVertices_[fromIdx].adjHead);
    }

    void upsertItemEdge(int fromId, int toId, int weight) {
        int fromIdx = getOrCreateItemIndex(fromId);
        getOrCreateItemIndex(toId);
        for (CoBidEdgeNode* cur = itemVertices_[fromIdx].adjHead; cur; cur = cur->next) {
            if (cur->neighborItemId == toId) {
                cur->weight += weight;
                return;
            }
        }
        itemVertices_[fromIdx].adjHead = new CoBidEdgeNode(toId, weight, itemVertices_[fromIdx].adjHead);
    }

    void updateDisputeEdge(int buyerId, int sellerId, bool makeDisputed) {
        int pairs[2][2] = {{buyerId, sellerId}, {sellerId, buyerId}};
        for (int p = 0; p < 2; p++) {
            int idx = findUserIndex(pairs[p][0]);
            if (idx < 0) continue;
            for (TrustEdgeNode* cur = userVertices_[idx].adjHead; cur; cur = cur->next) {
                if (cur->neighborUserId == pairs[p][1]) {
                    if (makeDisputed) {
                        if (cur->successfulDeals > 0) cur->successfulDeals--;
                        cur->disputedDeals++;
                    } else if (cur->disputedDeals > 0) {
                        cur->disputedDeals--;
                        cur->successfulDeals++;
                    }
                    break;
                }
            }
        }
    }

    // Recursive DFS: explores the seller's trading neighborhood to score trust.
    void dfsTrustRec(int vertexIdx, bool* visited, int depth, int maxDepth,
                     int* outIds, int& visitedCount, int& okDeals, int& dispDeals) const {
        if (vertexIdx < 0 || vertexIdx >= userVertexCount_ || visited[vertexIdx]) return;
        visited[vertexIdx] = true;
        if (outIds) outIds[visitedCount] = userVertices_[vertexIdx].userId;
        visitedCount++;
        if (depth >= maxDepth) return;

        for (TrustEdgeNode* e = userVertices_[vertexIdx].adjHead; e; e = e->next) {
            if (depth == 0) {
                okDeals += e->successfulDeals;
                dispDeals += e->disputedDeals;
            }
            int nextIdx = findUserIndex(e->neighborUserId);
            if (nextIdx >= 0 && !visited[nextIdx]) {
                dfsTrustRec(nextIdx, visited, depth + 1, maxDepth, outIds, visitedCount, okDeals, dispDeals);
            }
        }
    }

    // BFS over co-bidding item graph up to 2 hops to rank related items.
    int runCoBidBFS(const int* seedIndices, int seedCount, int maxResults, int*& outIds) const {
        if (seedCount <= 0 || maxResults <= 0 || itemVertexCount_ <= 1) {
            outIds = nullptr;
            return 0;
        }

        bool* visited = new bool[itemVertexCount_]();
        int* queue = new int[itemVertexCount_];
        int* depth = new int[itemVertexCount_]();
        int* candIds = new int[itemVertexCount_];
        int* candScore = new int[itemVertexCount_];

        int front = 0, rear = 0;
        for (int i = 0; i < seedCount; i++) {
            int idx = seedIndices[i];
            if (idx >= 0 && !visited[idx]) {
                visited[idx] = true;
                queue[rear++] = idx;
            }
        }

        int candCount = 0;
        while (front < rear) {
            int cur = queue[front++];
            if (depth[cur] >= 2) continue;
            for (CoBidEdgeNode* e = itemVertices_[cur].adjHead; e; e = e->next) {
                int nextIdx = findItemIndex(e->neighborItemId);
                if (nextIdx >= 0 && !visited[nextIdx]) {
                    visited[nextIdx] = true;
                    depth[nextIdx] = depth[cur] + 1;
                    queue[rear++] = nextIdx;
                    candIds[candCount] = itemVertices_[nextIdx].itemId;
                    candScore[candCount] = ((depth[cur] == 0) ? 1000 : 100) + e->weight;
                    candCount++;
                }
            }
        }

        for (int i = 1; i < candCount; i++) {
            int id = candIds[i], sc = candScore[i], j = i - 1;
            while (j >= 0 && candScore[j] < sc) {
                candIds[j + 1] = candIds[j];
                candScore[j + 1] = candScore[j];
                j--;
            }
            candIds[j + 1] = id;
            candScore[j + 1] = sc;
        }

        int count = (candCount < maxResults) ? candCount : maxResults;
        outIds = (count > 0) ? new int[count] : nullptr;
        for (int i = 0; i < count; i++) outIds[i] = candIds[i];

        delete[] candScore;
        delete[] candIds;
        delete[] depth;
        delete[] queue;
        delete[] visited;
        return count;
    }

public:
    TrustGraph()
        : userVertexCount_(0), userVertexCapacity_(16), itemVertexCount_(0), itemVertexCapacity_(16) {
        userVertices_ = new UserGraphVertex[userVertexCapacity_];
        itemVertices_ = new ItemGraphVertex[itemVertexCapacity_];
    }

    ~TrustGraph() {
        clear();
        delete[] userVertices_;
        delete[] itemVertices_;
    }

    void clear() {
        for (int i = 0; i < userVertexCount_; i++) {
            while (userVertices_[i].adjHead) {
                TrustEdgeNode* next = userVertices_[i].adjHead->next;
                delete userVertices_[i].adjHead;
                userVertices_[i].adjHead = next;
            }
        }
        userVertexCount_ = 0;

        for (int i = 0; i < itemVertexCount_; i++) {
            while (itemVertices_[i].adjHead) {
                CoBidEdgeNode* next = itemVertices_[i].adjHead->next;
                delete itemVertices_[i].adjHead;
                itemVertices_[i].adjHead = next;
            }
        }
        itemVertexCount_ = 0;
    }

    void recordCompletedTransaction(int buyerId, int sellerId, double amount, bool isDisputed = false) {
        if (buyerId <= 0 || sellerId <= 0 || buyerId == sellerId) return;
        double cleanAmt = (amount > 0.0) ? amount : 0.0;
        upsertUserEdge(buyerId, sellerId, cleanAmt, isDisputed);
        upsertUserEdge(sellerId, buyerId, cleanAmt, isDisputed);
    }

    void markTransactionDisputed(int buyerId, int sellerId) { updateDisputeEdge(buyerId, sellerId, true); }
    void resolveTransactionDispute(int buyerId, int sellerId) { updateDisputeEdge(buyerId, sellerId, false); }

    void recordCoBiddingRelation(int itemIdA, int itemIdB, int weight = 1) {
        if (itemIdA <= 0 || itemIdB <= 0 || itemIdA == itemIdB || weight <= 0) return;
        upsertItemEdge(itemIdA, itemIdB, weight);
        upsertItemEdge(itemIdB, itemIdA, weight);
    }

    void rebuildFromData(const Transaction* transactions, int txCount, const Bid* bids, int bidCount) {
        clear();
        for (int i = 0; i < txCount; i++) {
            recordCompletedTransaction(transactions[i].buyerId, transactions[i].sellerId,
                                       transactions[i].finalPrice, transactions[i].isDisputed);
        }
        if (!bids || bidCount <= 0) return;

        int* bidders = new int[bidCount];
        int bidderCount = 0;
        for (int i = 0; i < bidCount; i++) {
            if (!bids[i].isRetracted && bids[i].bidderId > 0 &&
                !arrayContains(bidders, bidderCount, bids[i].bidderId)) {
                bidders[bidderCount++] = bids[i].bidderId;
            }
        }

        int* items = new int[bidCount];
        for (int b = 0; b < bidderCount; b++) {
            int itemCount = 0;
            for (int i = 0; i < bidCount; i++) {
                if (!bids[i].isRetracted && bids[i].bidderId == bidders[b] &&
                    bids[i].itemId > 0 && !arrayContains(items, itemCount, bids[i].itemId)) {
                    items[itemCount++] = bids[i].itemId;
                }
            }
            for (int i = 0; i < itemCount; i++) {
                for (int j = i + 1; j < itemCount; j++) {
                    recordCoBiddingRelation(items[i], items[j], 1);
                }
            }
        }
        delete[] items;
        delete[] bidders;
    }

    double computeSellerTrustScoreDFS(int sellerId) const {
        int startIdx = findUserIndex(sellerId);
        if (startIdx < 0) return 85.0;

        bool* visited = new bool[userVertexCount_]();
        int visitedCount = 0, okDeals = 0, dispDeals = 0;
        dfsTrustRec(startIdx, visited, 0, 2, nullptr, visitedCount, okDeals, dispDeals);
        delete[] visited;

        int partners = (visitedCount > 0) ? (visitedCount - 1) : 0;
        double score = 85.0 + (okDeals * 3.0) + (partners * 1.5) - (dispDeals * 20.0);
        if (score < 0.0) score = 0.0;
        if (score > 100.0) score = 100.0;
        return score;
    }

    int getTrustedNetworkReachDFS(int startUserId, int*& outConnectedUserIds) const {
        int startIdx = findUserIndex(startUserId);
        if (startIdx < 0) { outConnectedUserIds = nullptr; return 0; }

        bool* visited = new bool[userVertexCount_]();
        int* temp = new int[userVertexCount_];
        int visitedCount = 0, ok = 0, disp = 0;
        dfsTrustRec(startIdx, visited, 0, userVertexCount_, temp, visitedCount, ok, disp);

        int partners = (visitedCount > 1) ? (visitedCount - 1) : 0;
        outConnectedUserIds = (partners > 0) ? new int[partners] : nullptr;
        int n = 0;
        for (int i = 0; i < visitedCount; i++) {
            if (temp[i] != startUserId) outConnectedUserIds[n++] = temp[i];
        }
        delete[] temp;
        delete[] visited;
        return partners;
    }

    int recommendItemsForBidderBFS(int bidderId, const Bid* allBids, int bidCount,
                                   int maxResults, int*& outRecommendedItemIds) const {
        if (bidderId <= 0 || !allBids || bidCount <= 0) {
            outRecommendedItemIds = nullptr;
            return 0;
        }
        int* seeds = new int[bidCount];
        int seedCount = 0;
        for (int i = 0; i < bidCount; i++) {
            if (!allBids[i].isRetracted && allBids[i].bidderId == bidderId) {
                int idx = findItemIndex(allBids[i].itemId);
                if (idx >= 0) seeds[seedCount++] = idx;
            }
        }
        int res = runCoBidBFS(seeds, seedCount, maxResults, outRecommendedItemIds);
        delete[] seeds;
        return res;
    }

    int getUserVertexCount() const { return userVertexCount_; }
    int getItemVertexCount() const { return itemVertexCount_; }
};

#endif
