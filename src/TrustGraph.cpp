#include "TrustGraph.h"

using namespace std;

static bool arrayHasInt(const int* arr, int count, int target) {
    for (int i = 0; i < count; i++) {
        if (arr[i] == target) {
            return true;
        }
    }
    return false;
}

TrustGraph::TrustGraph()
    : userVertices_(nullptr),
      userVertexCount_(0),
      userVertexCapacity_(16),
      itemVertices_(nullptr),
      itemVertexCount_(0),
      itemVertexCapacity_(16) {
    userVertices_ = new UserGraphVertex[userVertexCapacity_];
    itemVertices_ = new ItemGraphVertex[itemVertexCapacity_];
}

TrustGraph::~TrustGraph() {
    clear();
    delete[] userVertices_;
    userVertices_ = nullptr;
    delete[] itemVertices_;
    itemVertices_ = nullptr;
}

void TrustGraph::resizeUserVertices(int newCapacity) {
    if (newCapacity <= userVertexCapacity_) {
        return;
    }
    UserGraphVertex* newBuf = new UserGraphVertex[newCapacity];
    for (int i = 0; i < userVertexCount_; i++) {
        newBuf[i] = userVertices_[i];
    }
    delete[] userVertices_;
    userVertices_ = newBuf;
    userVertexCapacity_ = newCapacity;
}

void TrustGraph::resizeItemVertices(int newCapacity) {
    if (newCapacity <= itemVertexCapacity_) {
        return;
    }
    ItemGraphVertex* newBuf = new ItemGraphVertex[newCapacity];
    for (int i = 0; i < itemVertexCount_; i++) {
        newBuf[i] = itemVertices_[i];
    }
    delete[] itemVertices_;
    itemVertices_ = newBuf;
    itemVertexCapacity_ = newCapacity;
}

int TrustGraph::findUserVertexIndex(int userId) const {
    for (int i = 0; i < userVertexCount_; i++) {
        if (userVertices_[i].userId == userId) {
            return i;
        }
    }
    return -1;
}

int TrustGraph::getOrCreateUserVertexIndex(int userId) {
    int idx = findUserVertexIndex(userId);
    if (idx >= 0) {
        return idx;
    }
    if (userVertexCount_ >= userVertexCapacity_) {
        resizeUserVertices(userVertexCapacity_ * 2);
    }
    userVertices_[userVertexCount_] = UserGraphVertex(userId);
    return userVertexCount_++;
}

int TrustGraph::findItemVertexIndex(int itemId) const {
    for (int i = 0; i < itemVertexCount_; i++) {
        if (itemVertices_[i].itemId == itemId) {
            return i;
        }
    }
    return -1;
}

int TrustGraph::getOrCreateItemVertexIndex(int itemId) {
    int idx = findItemVertexIndex(itemId);
    if (idx >= 0) {
        return idx;
    }
    if (itemVertexCount_ >= itemVertexCapacity_) {
        resizeItemVertices(itemVertexCapacity_ * 2);
    }
    itemVertices_[itemVertexCount_] = ItemGraphVertex(itemId);
    return itemVertexCount_++;
}

void TrustGraph::upsertUserDirectedEdge(int fromUserId,
                                        int toUserId,
                                        double amount,
                                        bool isDisputed) {
    int fromIdx = getOrCreateUserVertexIndex(fromUserId);
    getOrCreateUserVertexIndex(toUserId);

    TrustEdgeNode* cur = userVertices_[fromIdx].adjHead;
    while (cur != nullptr) {
        if (cur->neighborUserId == toUserId) {
            if (isDisputed) {
                cur->disputedDeals++;
            } else {
                cur->successfulDeals++;
            }
            cur->totalVolume += amount;
            return;
        }
        cur = cur->next;
    }

    TrustEdgeNode* edge = new TrustEdgeNode(
        toUserId,
        isDisputed ? 0 : 1,
        isDisputed ? 1 : 0,
        amount);
    edge->next = userVertices_[fromIdx].adjHead;
    userVertices_[fromIdx].adjHead = edge;
}

void TrustGraph::upsertItemDirectedEdge(int fromItemId,
                                        int toItemId,
                                        int weightDelta) {
    int fromIdx = getOrCreateItemVertexIndex(fromItemId);
    getOrCreateItemVertexIndex(toItemId);

    CoBidEdgeNode* cur = itemVertices_[fromIdx].adjHead;
    while (cur != nullptr) {
        if (cur->neighborItemId == toItemId) {
            cur->weight += weightDelta;
            return;
        }
        cur = cur->next;
    }

    CoBidEdgeNode* edge = new CoBidEdgeNode(toItemId, weightDelta);
    edge->next = itemVertices_[fromIdx].adjHead;
    itemVertices_[fromIdx].adjHead = edge;
}

void TrustGraph::dfsTrustComponentRecursive(int vertexIndex,
                                            bool* visited,
                                            int depth,
                                            int maxDepth,
                                            int* outVisitedUserIds,
                                            int& visitedCount,
                                            int& totalSuccessDeals,
                                            int& totalDisputedDeals) const {
    if (vertexIndex < 0 || vertexIndex >= userVertexCount_ || visited[vertexIndex]) {
        return;
    }

    visited[vertexIndex] = true;
    if (outVisitedUserIds != nullptr) {
        outVisitedUserIds[visitedCount] = userVertices_[vertexIndex].userId;
    }
    visitedCount++;

    if (depth >= maxDepth) {
        return;
    }

    TrustEdgeNode* edge = userVertices_[vertexIndex].adjHead;
    while (edge != nullptr) {
        if (depth == 0) {
            totalSuccessDeals += edge->successfulDeals;
            totalDisputedDeals += edge->disputedDeals;
        }
        int neighborIdx = findUserVertexIndex(edge->neighborUserId);
        if (neighborIdx >= 0 && !visited[neighborIdx]) {
            dfsTrustComponentRecursive(neighborIdx,
                                       visited,
                                       depth + 1,
                                       maxDepth,
                                       outVisitedUserIds,
                                       visitedCount,
                                       totalSuccessDeals,
                                       totalDisputedDeals);
        }
        edge = edge->next;
    }
}

void TrustGraph::clear() {
    for (int i = 0; i < userVertexCount_; i++) {
        TrustEdgeNode* cur = userVertices_[i].adjHead;
        while (cur != nullptr) {
            TrustEdgeNode* nextEdge = cur->next;
            delete cur;
            cur = nextEdge;
        }
        userVertices_[i].adjHead = nullptr;
    }
    userVertexCount_ = 0;

    for (int i = 0; i < itemVertexCount_; i++) {
        CoBidEdgeNode* cur = itemVertices_[i].adjHead;
        while (cur != nullptr) {
            CoBidEdgeNode* nextEdge = cur->next;
            delete cur;
            cur = nextEdge;
        }
        itemVertices_[i].adjHead = nullptr;
    }
    itemVertexCount_ = 0;
}

void TrustGraph::recordCompletedTransaction(int buyerId,
                                            int sellerId,
                                            double amount,
                                            bool isDisputed) {
    if (buyerId <= 0 || sellerId <= 0 || buyerId == sellerId) {
        return;
    }
    double cleanAmount = (amount > 0.0) ? amount : 0.0;
    upsertUserDirectedEdge(buyerId, sellerId, cleanAmount, isDisputed);
    upsertUserDirectedEdge(sellerId, buyerId, cleanAmount, isDisputed);
}

void TrustGraph::markTransactionDisputed(int buyerId, int sellerId) {
    int pairs[2][2] = {{buyerId, sellerId}, {sellerId, buyerId}};
    for (int p = 0; p < 2; p++) {
        int idx = findUserVertexIndex(pairs[p][0]);
        if (idx < 0) {
            continue;
        }
        TrustEdgeNode* cur = userVertices_[idx].adjHead;
        while (cur != nullptr) {
            if (cur->neighborUserId == pairs[p][1]) {
                if (cur->successfulDeals > 0) {
                    cur->successfulDeals--;
                }
                cur->disputedDeals++;
                break;
            }
            cur = cur->next;
        }
    }
}

void TrustGraph::resolveTransactionDispute(int buyerId, int sellerId) {
    int pairs[2][2] = {{buyerId, sellerId}, {sellerId, buyerId}};
    for (int p = 0; p < 2; p++) {
        int idx = findUserVertexIndex(pairs[p][0]);
        if (idx < 0) {
            continue;
        }
        TrustEdgeNode* cur = userVertices_[idx].adjHead;
        while (cur != nullptr) {
            if (cur->neighborUserId == pairs[p][1]) {
                if (cur->disputedDeals > 0) {
                    cur->disputedDeals--;
                    cur->successfulDeals++;
                }
                break;
            }
            cur = cur->next;
        }
    }
}

void TrustGraph::recordCoBiddingRelation(int itemIdA, int itemIdB, int weight) {
    if (itemIdA <= 0 || itemIdB <= 0 || itemIdA == itemIdB || weight <= 0) {
        return;
    }
    upsertItemDirectedEdge(itemIdA, itemIdB, weight);
    upsertItemDirectedEdge(itemIdB, itemIdA, weight);
}

void TrustGraph::rebuildFromData(const Transaction* transactions,
                                 int txCount,
                                 const Bid* bids,
                                 int bidCount) {
    clear();

    if (transactions != nullptr) {
        for (int i = 0; i < txCount; i++) {
            recordCompletedTransaction(transactions[i].buyerId,
                                       transactions[i].sellerId,
                                       transactions[i].finalPrice,
                                       transactions[i].isDisputed);
        }
    }

    if (bids == nullptr || bidCount <= 0) {
        return;
    }

    int* distinctBidders = new int[bidCount];
    int bidderCount = 0;
    for (int i = 0; i < bidCount; i++) {
        if (!bids[i].isRetracted && bids[i].bidderId > 0 &&
            !arrayHasInt(distinctBidders, bidderCount, bids[i].bidderId)) {
            distinctBidders[bidderCount++] = bids[i].bidderId;
        }
    }

    int* bidderItems = new int[bidCount];
    for (int b = 0; b < bidderCount; b++) {
        int uid = distinctBidders[b];
        int itemCount = 0;
        for (int i = 0; i < bidCount; i++) {
            if (!bids[i].isRetracted && bids[i].bidderId == uid &&
                bids[i].itemId > 0 &&
                !arrayHasInt(bidderItems, itemCount, bids[i].itemId)) {
                bidderItems[itemCount++] = bids[i].itemId;
            }
        }
        for (int i = 0; i < itemCount; i++) {
            for (int j = i + 1; j < itemCount; j++) {
                recordCoBiddingRelation(bidderItems[i], bidderItems[j], 1);
            }
        }
    }

    delete[] bidderItems;
    delete[] distinctBidders;
}

double TrustGraph::computeSellerTrustScoreDFS(int sellerId) const {
    int startIdx = findUserVertexIndex(sellerId);
    if (startIdx < 0) {
        return 85.0; // Neutral baseline for sellers with no completed deals yet
    }

    bool* visited = new bool[userVertexCount_];
    for (int i = 0; i < userVertexCount_; i++) {
        visited[i] = false;
    }

    int visitedCount = 0;
    int successDeals = 0;
    int disputedDeals = 0;

    dfsTrustComponentRecursive(startIdx,
                               visited,
                               0,
                               2,
                               nullptr,
                               visitedCount,
                               successDeals,
                               disputedDeals);
    delete[] visited;

    int connectedPartners = (visitedCount > 0) ? (visitedCount - 1) : 0;
    double score = 85.0 + (successDeals * 3.0) + (connectedPartners * 1.5) - (disputedDeals * 20.0);

    if (score < 0.0) {
        score = 0.0;
    } else if (score > 100.0) {
        score = 100.0;
    }
    return score;
}

int TrustGraph::getTrustedNetworkReachDFS(int startUserId,
                                          int*& outConnectedUserIds) const {
    int startIdx = findUserVertexIndex(startUserId);
    if (startIdx < 0) {
        outConnectedUserIds = nullptr;
        return 0;
    }

    bool* visited = new bool[userVertexCount_];
    for (int i = 0; i < userVertexCount_; i++) {
        visited[i] = false;
    }
    int* tempVisited = new int[userVertexCount_];
    int visitedCount = 0;
    int dummySuccess = 0;
    int dummyDispute = 0;

    dfsTrustComponentRecursive(startIdx,
                               visited,
                               0,
                               userVertexCount_,
                               tempVisited,
                               visitedCount,
                               dummySuccess,
                               dummyDispute);

    int partnerCount = (visitedCount > 1) ? (visitedCount - 1) : 0;
    if (partnerCount == 0) {
        outConnectedUserIds = nullptr;
    } else {
        outConnectedUserIds = new int[partnerCount];
        int writeIdx = 0;
        for (int i = 0; i < visitedCount; i++) {
            if (tempVisited[i] != startUserId) {
                outConnectedUserIds[writeIdx++] = tempVisited[i];
            }
        }
    }

    delete[] tempVisited;
    delete[] visited;
    return partnerCount;
}

int TrustGraph::recommendSimilarItemsBFS(int seedItemId,
                                         int maxResults,
                                         int*& outRecommendedItemIds) const {
    int seedIdx = findItemVertexIndex(seedItemId);
    if (seedIdx < 0 || maxResults <= 0 || itemVertexCount_ <= 1) {
        outRecommendedItemIds = nullptr;
        return 0;
    }

    bool* visited = new bool[itemVertexCount_];
    int* bfsQueue = new int[itemVertexCount_];
    int* depthArr = new int[itemVertexCount_];
    int* candidateIds = new int[itemVertexCount_];
    int* candidateScore = new int[itemVertexCount_];

    for (int i = 0; i < itemVertexCount_; i++) {
        visited[i] = false;
        depthArr[i] = 0;
    }

    int qFront = 0;
    int qRear = 0;
    visited[seedIdx] = true;
    bfsQueue[qRear++] = seedIdx;

    int candidateCount = 0;

    while (qFront < qRear) {
        int curIdx = bfsQueue[qFront++];
        int curDepth = depthArr[curIdx];
        if (curDepth >= 2) {
            continue;
        }

        CoBidEdgeNode* edge = itemVertices_[curIdx].adjHead;
        while (edge != nullptr) {
            int nextIdx = findItemVertexIndex(edge->neighborItemId);
            if (nextIdx >= 0 && !visited[nextIdx]) {
                visited[nextIdx] = true;
                depthArr[nextIdx] = curDepth + 1;
                bfsQueue[qRear++] = nextIdx;

                int hopBonus = (curDepth == 0) ? 1000 : 100;
                candidateIds[candidateCount] = itemVertices_[nextIdx].itemId;
                candidateScore[candidateCount] = hopBonus + edge->weight;
                candidateCount++;
            }
            edge = edge->next;
        }
    }

    for (int i = 1; i < candidateCount; i++) {
        int keyId = candidateIds[i];
        int keyScore = candidateScore[i];
        int j = i - 1;
        while (j >= 0 && candidateScore[j] < keyScore) {
            candidateIds[j + 1] = candidateIds[j];
            candidateScore[j + 1] = candidateScore[j];
            j--;
        }
        candidateIds[j + 1] = keyId;
        candidateScore[j + 1] = keyScore;
    }

    int resultCount = (candidateCount < maxResults) ? candidateCount : maxResults;
    if (resultCount == 0) {
        outRecommendedItemIds = nullptr;
    } else {
        outRecommendedItemIds = new int[resultCount];
        for (int i = 0; i < resultCount; i++) {
            outRecommendedItemIds[i] = candidateIds[i];
        }
    }

    delete[] candidateScore;
    delete[] candidateIds;
    delete[] depthArr;
    delete[] bfsQueue;
    delete[] visited;
    return resultCount;
}

int TrustGraph::recommendItemsForBidderBFS(int bidderId,
                                           const Bid* allBids,
                                           int bidCount,
                                           int maxResults,
                                           int*& outRecommendedItemIds) const {
    if (bidderId <= 0 || allBids == nullptr || bidCount <= 0 ||
        maxResults <= 0 || itemVertexCount_ <= 1) {
        outRecommendedItemIds = nullptr;
        return 0;
    }

    bool* visited = new bool[itemVertexCount_];
    int* bfsQueue = new int[itemVertexCount_];
    int* depthArr = new int[itemVertexCount_];
    int* candidateIds = new int[itemVertexCount_];
    int* candidateScore = new int[itemVertexCount_];

    for (int i = 0; i < itemVertexCount_; i++) {
        visited[i] = false;
        depthArr[i] = 0;
    }

    int qFront = 0;
    int qRear = 0;

    for (int i = 0; i < bidCount; i++) {
        if (!allBids[i].isRetracted && allBids[i].bidderId == bidderId) {
            int idx = findItemVertexIndex(allBids[i].itemId);
            if (idx >= 0 && !visited[idx]) {
                visited[idx] = true;
                depthArr[idx] = 0;
                bfsQueue[qRear++] = idx;
            }
        }
    }

    int candidateCount = 0;
    while (qFront < qRear) {
        int curIdx = bfsQueue[qFront++];
        int curDepth = depthArr[curIdx];
        if (curDepth >= 2) {
            continue;
        }

        CoBidEdgeNode* edge = itemVertices_[curIdx].adjHead;
        while (edge != nullptr) {
            int nextIdx = findItemVertexIndex(edge->neighborItemId);
            if (nextIdx >= 0 && !visited[nextIdx]) {
                visited[nextIdx] = true;
                depthArr[nextIdx] = curDepth + 1;
                bfsQueue[qRear++] = nextIdx;

                int hopBonus = (curDepth == 0) ? 1000 : 100;
                candidateIds[candidateCount] = itemVertices_[nextIdx].itemId;
                candidateScore[candidateCount] = hopBonus + edge->weight;
                candidateCount++;
            }
            edge = edge->next;
        }
    }

    for (int i = 1; i < candidateCount; i++) {
        int keyId = candidateIds[i];
        int keyScore = candidateScore[i];
        int j = i - 1;
        while (j >= 0 && candidateScore[j] < keyScore) {
            candidateIds[j + 1] = candidateIds[j];
            candidateScore[j + 1] = candidateScore[j];
            j--;
        }
        candidateIds[j + 1] = keyId;
        candidateScore[j + 1] = keyScore;
    }

    int resultCount = (candidateCount < maxResults) ? candidateCount : maxResults;
    if (resultCount == 0) {
        outRecommendedItemIds = nullptr;
    } else {
        outRecommendedItemIds = new int[resultCount];
        for (int i = 0; i < resultCount; i++) {
            outRecommendedItemIds[i] = candidateIds[i];
        }
    }

    delete[] candidateScore;
    delete[] candidateIds;
    delete[] depthArr;
    delete[] bfsQueue;
    delete[] visited;
    return resultCount;
}

int TrustGraph::getUserVertexCount() const {
    return userVertexCount_;
}

int TrustGraph::getItemVertexCount() const {
    return itemVertexCount_;
}
