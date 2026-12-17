#ifndef TRUST_GRAPH_H
#define TRUST_GRAPH_H

#include "Models.h"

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

    int findUserIndex(int userId) const;
    int getOrCreateUserIndex(int userId);
    int findItemIndex(int itemId) const;
    int getOrCreateItemIndex(int itemId);

    void upsertUserEdge(int fromId, int toId, double amount, bool isDisputed);
    void upsertItemEdge(int fromId, int toId, int weight);
    void updateDisputeEdge(int buyerId, int sellerId, bool makeDisputed);

    void dfsTrustRec(int vertexIdx, bool* visited, int depth, int maxDepth,
                     int* outIds, int& visitedCount, int& okDeals, int& dispDeals) const;
    int runCoBidBFS(const int* seedIndices, int seedCount, int maxResults, int*& outIds) const;

public:
    TrustGraph();
    ~TrustGraph();

    void clear();
    void recordCompletedTransaction(int buyerId, int sellerId, double amount, bool isDisputed = false);
    void markTransactionDisputed(int buyerId, int sellerId) { updateDisputeEdge(buyerId, sellerId, true); }
    void resolveTransactionDispute(int buyerId, int sellerId) { updateDisputeEdge(buyerId, sellerId, false); }
    void recordCoBiddingRelation(int itemIdA, int itemIdB, int weight = 1);
    void rebuildFromData(const Transaction* transactions, int txCount, const Bid* bids, int bidCount);

    double computeSellerTrustScoreDFS(int sellerId) const;
    int getTrustedNetworkReachDFS(int startUserId, int*& outConnectedUserIds) const;
    int recommendItemsForBidderBFS(int bidderId, const Bid* allBids, int bidCount,
                                   int maxResults, int*& outRecommendedItemIds) const;

    int getUserVertexCount() const { return userVertexCount_; }
    int getItemVertexCount() const { return itemVertexCount_; }
};

#endif
