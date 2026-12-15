#ifndef TRUST_GRAPH_H
#define TRUST_GRAPH_H

#include "Models.h"
#include <string>

struct TrustEdgeNode {
    int neighborUserId;
    int successfulDeals;
    int disputedDeals;
    double totalVolume;
    TrustEdgeNode* next;

    TrustEdgeNode(int neighborId, int successCount, int disputeCount, double volume)
        : neighborUserId(neighborId),
          successfulDeals(successCount),
          disputedDeals(disputeCount),
          totalVolume(volume),
          next(nullptr) {}
};

struct UserGraphVertex {
    int userId;
    TrustEdgeNode* adjHead;

    UserGraphVertex() : userId(-1), adjHead(nullptr) {}
    explicit UserGraphVertex(int id) : userId(id), adjHead(nullptr) {}
};

struct CoBidEdgeNode {
    int neighborItemId;
    int weight;
    CoBidEdgeNode* next;

    CoBidEdgeNode(int itemId, int edgeWeight)
        : neighborItemId(itemId), weight(edgeWeight), next(nullptr) {}
};

struct ItemGraphVertex {
    int itemId;
    CoBidEdgeNode* adjHead;

    ItemGraphVertex() : itemId(-1), adjHead(nullptr) {}
    explicit ItemGraphVertex(int id) : itemId(id), adjHead(nullptr) {}
};

// Adjacency-list graphs for user trust scores (DFS) and co-bid item recommendations (BFS).
class TrustGraph {
private:
    UserGraphVertex* userVertices_;
    int userVertexCount_;
    int userVertexCapacity_;

    ItemGraphVertex* itemVertices_;
    int itemVertexCount_;
    int itemVertexCapacity_;

    void resizeUserVertices(int newCapacity);
    void resizeItemVertices(int newCapacity);

    int findUserVertexIndex(int userId) const;
    int getOrCreateUserVertexIndex(int userId);
    int findItemVertexIndex(int itemId) const;
    int getOrCreateItemVertexIndex(int itemId);

    void upsertUserDirectedEdge(int fromUserId,
                                int toUserId,
                                double amount,
                                bool isDisputed);
    void upsertItemDirectedEdge(int fromItemId, int toItemId, int weightDelta);

    void dfsTrustComponentRecursive(int vertexIndex,
                                    bool* visited,
                                    int depth,
                                    int maxDepth,
                                    int* outVisitedUserIds,
                                    int& visitedCount,
                                    int& totalSuccessDeals,
                                    int& totalDisputedDeals) const;

public:
    TrustGraph();
    ~TrustGraph();

    TrustGraph(const TrustGraph&) = delete;
    TrustGraph& operator=(const TrustGraph&) = delete;

    void clear();

    void recordCompletedTransaction(int buyerId,
                                    int sellerId,
                                    double amount,
                                    bool isDisputed = false);

    void markTransactionDisputed(int buyerId, int sellerId);
    void resolveTransactionDispute(int buyerId, int sellerId);
    void recordCoBiddingRelation(int itemIdA, int itemIdB, int weight = 1);

    void rebuildFromData(const Transaction* transactions,
                         int txCount,
                         const Bid* bids,
                         int bidCount);

    // Returns a seller trust score from 0.0 to 100.0 using DFS.
    double computeSellerTrustScoreDFS(int sellerId) const;

    // Array-returning methods allocate output arrays that the caller must delete[].
    int getTrustedNetworkReachDFS(int startUserId,
                                  int*& outConnectedUserIds) const;

    int recommendSimilarItemsBFS(int seedItemId,
                                 int maxResults,
                                 int*& outRecommendedItemIds) const;

    int recommendItemsForBidderBFS(int bidderId,
                                   const Bid* allBids,
                                   int bidCount,
                                   int maxResults,
                                   int*& outRecommendedItemIds) const;

    int getUserVertexCount() const;
    int getItemVertexCount() const;
};

#endif
