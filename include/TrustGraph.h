#ifndef TRUST_GRAPH_H
#define TRUST_GRAPH_H

// ============================================================================
// File: include/TrustGraph.h
// Project: Online Auction Management System (CS-222 DSA Semester Project)
// Feature: Feature 7 — Seller-Buyer Trust Network & Item Recommendation Engine
// DSA Concepts:
//   1. Graph using Adjacency Lists (two custom graphs):
//      a) User Trust Network (Buyer <-> Seller transaction & dispute edges)
//      b) Item Co-Bidding Network (Item <-> Item co-bid edges)
//   2. Depth-First Search (DFS — Recursive) for Seller Trust Score & cluster
//      reachability analysis (Time Complexity: O(V + E))
//   3. Breadth-First Search (BFS — Custom Array Queue) for related item
//      recommendations within N hops (Time Complexity: O(V + E))
//   4. Classes with Nodes (TrustEdgeNode, CoBidEdgeNode)
// ============================================================================

#include "Models.h"
#include <string>

// Adjacency List Edge Node in the Buyer-Seller Trust Network
struct TrustEdgeNode {
    int neighborUserId;   // Connected buyer/seller userId
    int successfulDeals;  // Count of clean completed transactions
    int disputedDeals;    // Count of disputed transactions
    double totalVolume;   // Cumulative transaction value across this edge
    TrustEdgeNode* next;

    TrustEdgeNode(int neighborId, int successCount, int disputeCount, double volume)
        : neighborUserId(neighborId),
          successfulDeals(successCount),
          disputedDeals(disputeCount),
          totalVolume(volume),
          next(nullptr) {}
};

// Vertex entry in the User Trust Network Adjacency List
struct UserGraphVertex {
    int userId;
    TrustEdgeNode* adjHead;

    UserGraphVertex() : userId(-1), adjHead(nullptr) {}
    explicit UserGraphVertex(int id) : userId(id), adjHead(nullptr) {}
};

// Adjacency List Edge Node in the Item Co-Bidding Recommendation Graph
struct CoBidEdgeNode {
    int neighborItemId; // Co-bid item ID
    int weight;         // Number of shared bidders between the two items
    CoBidEdgeNode* next;

    CoBidEdgeNode(int itemId, int edgeWeight)
        : neighborItemId(itemId), weight(edgeWeight), next(nullptr) {}
};

// Vertex entry in the Item Co-Bidding Adjacency List
struct ItemGraphVertex {
    int itemId;
    CoBidEdgeNode* adjHead;

    ItemGraphVertex() : itemId(-1), adjHead(nullptr) {}
    explicit ItemGraphVertex(int id) : itemId(id), adjHead(nullptr) {}
};

class TrustGraph {
private:
    // --- Graph 1: User Buyer-Seller Trust Network ---
    UserGraphVertex* userVertices_;
    int userVertexCount_;
    int userVertexCapacity_;

    // --- Graph 2: Item Co-Bidding Recommendation Network ---
    ItemGraphVertex* itemVertices_;
    int itemVertexCount_;
    int itemVertexCapacity_;

    // Dynamic array resizing helpers
    void resizeUserVertices(int newCapacity);
    void resizeItemVertices(int newCapacity);

    // Vertex index lookups & creation
    int findUserVertexIndex(int userId) const;
    int getOrCreateUserVertexIndex(int userId);
    int findItemVertexIndex(int itemId) const;
    int getOrCreateItemVertexIndex(int itemId);

    // Directed edge upsert helpers (called symmetrically for undirected edges)
    void upsertUserDirectedEdge(int fromUserId,
                                int toUserId,
                                double amount,
                                bool isDisputed);
    void upsertItemDirectedEdge(int fromItemId, int toItemId, int weightDelta);

    // Recursive DFS helper exploring connected trust network component.
    // Accumulates partner reach, successful deals, and dispute penalties.
    // Time Complexity: O(V + E)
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

    // Prevent accidental shallow copying of adjacency lists (Rule of Three)
    TrustGraph(const TrustGraph&) = delete;
    TrustGraph& operator=(const TrustGraph&) = delete;

    // Frees all adjacency list edge nodes and vertex arrays. Time: O(V + E)
    void clear();

    // --- Graph Construction & Updates (Breakdown 7.1) ---

    // Adds/updates an undirected buyer <-> seller trust edge on auction close.
    // Time Complexity: O(V + deg(u))
    void recordCompletedTransaction(int buyerId,
                                    int sellerId,
                                    double amount,
                                    bool isDisputed = false);

    // Updates dispute counters when Admin opens or resolves a dispute (Req 3.4).
    // Time Complexity: O(V + deg(u))
    void markTransactionDisputed(int buyerId, int sellerId);
    void resolveTransactionDispute(int buyerId, int sellerId);

    // Adds/strengthens undirected co-bidding edge between two items.
    // Time Complexity: O(V + deg(u))
    void recordCoBiddingRelation(int itemIdA, int itemIdB, int weight = 1);

    // Reconstructs both TrustGraph adjacency lists from saved Transactions & Bids
    // at application startup. Time Complexity: O(T + B^2_per_user)
    void rebuildFromData(const Transaction* transactions,
                         int txCount,
                         const Bid* bids,
                         int bidCount);

    // --- DFS Trust Analytics (Breakdown 7.2) ---

    // Runs recursive DFS from sellerId (depth <= 2) to compute a normalized
    // seller trust score in [0.0, 100.0] based on verified trading reach,
    // successful volume, and dispute penalties. Time Complexity: O(V + E)
    double computeSellerTrustScoreDFS(int sellerId) const;

    // Runs recursive DFS to collect all users connected to startUserId.
    // Allocates `outConnectedUserIds` (caller `delete[]`s). Time: O(V + E)
    int getTrustedNetworkReachDFS(int startUserId,
                                  int*& outConnectedUserIds) const;

    // --- BFS Item Recommendation Engine (Breakdown 7.2) ---

    // Runs BFS from seedItemId using an internal custom array queue to find
    // up to `maxResults` related item IDs (level-1 & level-2 co-bid items).
    // Allocates `outRecommendedItemIds` (caller `delete[]`s). Time: O(V + E)
    int recommendSimilarItemsBFS(int seedItemId,
                                 int maxResults,
                                 int*& outRecommendedItemIds) const;

    // Runs multi-source BFS seeded from items a bidder previously bid on,
    // excluding items they already bid on, returning up to `maxResults` IDs.
    // Allocates `outRecommendedItemIds` (caller `delete[]`s). Time: O(V + E)
    int recommendItemsForBidderBFS(int bidderId,
                                   const Bid* allBids,
                                   int bidCount,
                                   int maxResults,
                                   int*& outRecommendedItemIds) const;

    // --- Graph Metrics for Admin Reporting ---
    int getUserVertexCount() const; // O(1)
    int getItemVertexCount() const; // O(1)
};

#endif // TRUST_GRAPH_H
