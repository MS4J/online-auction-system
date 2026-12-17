# DSA Concepts & Where They Are Used (`info.md`)

This project has a simplified header-free structure where all `.h` files were merged directly into `src/*.cpp` and included by `src/main.cpp` (zero STL containers such as `std::vector`, `std::map`, `std::list`, `std::stack`, `std::queue`, `std::priority_queue`, or `std::sort`).

---

## Quick Summary Table

| # | DSA Concept | File(s) | Classes / Structs / Functions | Where Used in the System |
|---|---|---|---|---|
| 1 | **Dynamic Resizing Arrays** | `src/Models.cpp`, `src/ItemCatalog.cpp`, `src/BiddingEngine.cpp`, `src/BidHistory.cpp`, `src/NotificationQueue.cpp`, `src/TrustGraph.cpp`, `src/FileStorage.cpp`, `src/main.cpp` | `growArray`, `ItemCatalog::items_`, `MaxBidHeap::heap_`, `BidUndoArrayStack::data_`, `ClosingArrayQueue::itemIds_`, `NotificationQueue::dispatchedInbox_`, `TrustGraph::userVertices_` / `itemVertices_`, `AuctionApp::transactions_` | Storing auction listings, heap elements, undo stack, circular queue, notification inbox, graph vertices, file loading buffers, and completed transactions |
| 2 | **Hash Maps (Separate Chaining)** | `src/UserManager.cpp`, `src/ItemCatalog.cpp`, `src/BiddingEngine.cpp` | `UserManager` (`UserHashNode`, `hashUsername` polynomial rolling hash), `ItemCatalog` (`ItemIndexNode`, `hashItemId` modulo hash), `BiddingEngine` (`ItemHeapBucketNode`, `hashItemId`) | `O(1)` average user login/registration lookup, `O(1)` average item ID lookup, and mapping each item ID to its `MaxBidHeap` |
| 3 | **General N-ary Tree (First-Child / Next-Sibling)** | `src/CategoryTree.cpp` | `CategoryTree`, `CategoryNode` (`parent`, `firstChild`, `nextSibling`) | Hierarchical auction categories and subcategories (e.g., `Electronics > Smartphones`) |
| 4 | **Recursion** | `src/CategoryTree.cpp`, `src/ItemCatalog.cpp`, `src/TrustGraph.cpp` | `CategoryTree` (`findByIdRec`, `findByNameRec`, `formatTreeRec`, `collectIdsRec`, `exportPreOrderRec`, `countNodesRec`, `heightRec`, `destroySubtreeRec`), `ItemCatalog` (`mergeSortRec`, `binarySearchRec`), `TrustGraph` (`dfsTrustRec`) | Category tree traversal/height/cleanup, divide-and-conquer Merge Sort, recursive Binary Search, and recursive Graph DFS |
| 5 | **Binary Max-Heap (Priority Queue)** | `src/BiddingEngine.cpp` | `MaxBidHeap` (`push`, `peekMax`, `extractMax`, `removeBidById`, `siftUp`, `siftDown`) | Live bidding engine: keeps the highest bid (with earliest timestamp tie-breaker) at the top in `O(1)` peek / `O(log m)` update |
| 6 | **Singly Linked List** | `src/NotificationQueue.cpp`, `src/UserManager.cpp`, `src/ItemCatalog.cpp`, `src/BiddingEngine.cpp`, `src/TrustGraph.cpp` | `WatchlistSinglyList` (`WatchlistNode`), hash bucket chains (`UserHashNode`, `ItemIndexNode`, `ItemHeapBucketNode`), graph adjacency lists (`TrustEdgeNode`, `CoBidEdgeNode`) | Bidder item watchlist (`add`, `remove`, `removeAllForItem`), hash-table collision chains, and graph neighbor lists |
| 7 | **Doubly Linked List** | `src/BidHistory.cpp` | `BidHistory` (`BidHistoryNode` with `prev` and `next`, `head_`, `tail_`, `getItemHistoryForward`, `getItemHistoryBackward`, `getUserBidHistory`) | Chronological bid history supporting both forward (`head -> tail`) and reverse (`tail -> head`) traversal |
| 8 | **Circular Linked List** | `src/NotificationQueue.cpp` | `FeaturedCircularList` (`FeaturedTickerNode`, `tail_->next` points to head, `cursor_`) | Rotating featured auction banner ticker on the Bidder Dashboard |
| 9 | **Array-Based Stack** | `src/BidHistory.cpp` | `BidUndoArrayStack` (`push`, `pop`, `popLatestForUserAndItem`) | Bidder bid retraction / undo feature (restoring the previous highest bid when retracted) |
| 10 | **Linked-List Stack** | `src/BidHistory.cpp` | `AuditLinkedListStack` (`AuditStackNode`, `push`, `exportAll`) | LIFO Admin audit trail (most recent bid, moderation, and dispute events on top) |
| 11 | **Circular Array Queue** | `src/NotificationQueue.cpp` | `ClosingArrayQueue` (`frontIndex_`, `rearIndex_`, `enqueue`, `dequeue`, `resize`) | Queuing expired active auction item IDs waiting to be closed and settled |
| 12 | **Linked-List Queue (FIFO)** | `src/NotificationQueue.cpp`, `src/TrustGraph.cpp` | `AlertLinkedListQueue` (`AlertQueueNode`, `front_`, `rear_`, `enqueue`, `dequeue`), BFS queue in `TrustGraph::runCoBidBFS` | FIFO outbid/win/sold/expiry alert delivery (`NotificationQueue`) and level-order BFS traversal (`TrustGraph`) |
| 13 | **Sorting Algorithms (Merge, Insertion, Bubble)** | `src/ItemCatalog.cpp`, `src/UserManager.cpp`, `src/TrustGraph.cpp` | `ItemCatalog` (`mergeSort`, `insertionSort`, `bubbleSort`, `sortItems`), `UserManager::exportAllUsers` (Insertion Sort), `TrustGraph::runCoBidBFS` (Insertion Sort) | Multi-criteria sorting of auction listings by price, remaining time, or bid count; sorting users by ID and recommendations by score |
| 14 | **Binary Search** | `src/ItemCatalog.cpp` | `ItemCatalog::binarySearchById` & `binarySearchRec` | `O(log n)` exact item lookup by ID on a Merge-Sorted array of items |
| 15 | **Graphs (Adjacency List) + DFS & BFS** | `src/TrustGraph.cpp` | `TrustGraph`, `UserGraphVertex` + `TrustEdgeNode` (DFS: `computeSellerTrustScoreDFS`, `getTrustedNetworkReachDFS`), `ItemGraphVertex` + `CoBidEdgeNode` (BFS: `recommendItemsForBidderBFS`) | Computing seller trust scores & connected trading reach via recursive DFS; recommending related auctions from co-bidding history via BFS |
| 16 | **File Handling (`\|`-Delimited Text Files)** | `src/FileStorage.cpp`, `src/Models.cpp` | `FileStorage` (`saveUsers`/`loadUsers`, `saveCategories`/`loadCategories`, `saveItems`/`loadItems`, `saveBidState`/`loadBidState`, `saveNotificationState`/`loadNotificationState`, `saveTransactions`/`loadTransactions`), `sanitizeField` | Persistent storage in `data/*.txt` (`users.txt`, `categories.txt`, `items.txt`, `bids.txt`, `audit_logs.txt`, `notifications.txt`, `transactions.txt`) |
| 17 | **Classes with Nodes** | `src/UserManager.cpp`, `src/CategoryTree.cpp`, `src/ItemCatalog.cpp`, `src/BiddingEngine.cpp`, `src/BidHistory.cpp`, `src/NotificationQueue.cpp`, `src/TrustGraph.cpp` | 11 custom Node structs: `UserHashNode`, `CategoryNode`, `ItemIndexNode`, `ItemHeapBucketNode`, `BidHistoryNode`, `AuditStackNode`, `AlertQueueNode`, `WatchlistNode`, `FeaturedTickerNode`, `TrustEdgeNode`, `CoBidEdgeNode` | Pointer-based custom nodes managed inside classes with constructors/destructors |

---

## File-by-File Breakdown

### 1. `src/Models.cpp`
- **Shared Models & Enums:** `User`, `CategoryInfo`, `AuctionItem`, `Bid`, `Transaction`, `Notification`, `AuditLogEntry`, plus `UserRole`, `UserStatus`, `AuctionStatus`, `NotificationType`.
- **Dynamic Array Helper:** `growArray<T>()` doubles array capacity when full (used across modules instead of `std::vector`).
- **Linear Search Helper:** `arrayContains()` checks if an integer ID exists in a raw array.
- **File Sanitization & Utilities:** `sanitizeField()`, `trimText()`, `toLowerText()`, `formatMoney()`, `formatTimestamp()`.

### 2. `src/UserManager.cpp`
- **Hash Map (Separate Chaining):** `UserManager` uses `buckets_[101]` of `UserHashNode*` linked chains.
- **Polynomial Rolling Hash:** `hashUsername()` hashes lowercase usernames (`hash = (hash * 31 + ch) % 101`) for `O(1)` average login, registration, and password-recovery lookup.
- **Insertion Sort:** `exportAllUsers()` sorts exported `User` records by `userId`.

### 3. `src/CategoryTree.cpp`
- **General N-ary Tree (LCRS):** `CategoryTree` stores `CategoryNode` pointers (`parent`, `firstChild`, `nextSibling`).
- **Recursion:** 8 recursive tree methods (`findByIdRec`, `findByNameRec`, `formatTreeRec`, `collectIdsRec`, `exportPreOrderRec`, `countNodesRec`, `heightRec`, `destroySubtreeRec`).

### 4. `src/ItemCatalog.cpp`
- **Dynamic Resizing Array:** `items_` stores all `AuctionItem` objects, growing via `growArray()`.
- **Hash Map (Separate Chaining):** `idBuckets_[101]` of `ItemIndexNode*` maps `itemId` to array index via modulo hashing (`hashItemId()`).
- **Sorting Algorithms:** `mergeSort()` (`O(n log n)` recursive), `insertionSort()` (`O(n^2)`), and `bubbleSort()` (`O(n^2)` with early exit).
- **Recursive Binary Search:** `binarySearchById()` / `binarySearchRec()` finds an item by `itemId` in `O(log n)` on a sorted array.

### 5. `src/BiddingEngine.cpp`
- **Binary Max-Heap (Priority Queue):** `MaxBidHeap` uses a dynamic `Bid* heap_` array with `siftUp()`, `siftDown()`, `push()`, `peekMax()`, `extractMax()`, and `removeBidById()`.
- **Hash Map (Separate Chaining):** `BiddingEngine` maps each `itemId` to its own `MaxBidHeap*` via `ItemHeapBucketNode` chains.

### 6. `src/BidHistory.cpp`
- **Doubly Linked List:** `BidHistory` maintains `head_` and `tail_` of `BidHistoryNode` (`prev`, `next`) for forward (`head -> tail`) and backward (`tail -> head`) bid history.
- **Array-Based Stack:** `BidUndoArrayStack` stores active bids in a dynamic `Bid*` array to retract/undo a bidder's most recent bid on an item.
- **Linked-List Stack:** `AuditLinkedListStack` pushes `AuditStackNode` entries in LIFO order for the Admin audit trail.

### 7. `src/NotificationQueue.cpp`
- **Circular Array Queue:** `ClosingArrayQueue` buffers expired `itemId`s using `frontIndex_`, `rearIndex_`, and modulo wrap-around.
- **Linked-List Queue (FIFO):** `AlertLinkedListQueue` queues `Notification` items in `AlertQueueNode` chains from `front_` to `rear_`.
- **Singly Linked List:** `WatchlistSinglyList` tracks `(userId, itemId)` pairs with `WatchlistNode`.
- **Circular Linked List:** `FeaturedCircularList` rotates featured auction banners using `FeaturedTickerNode` where `tail_->next` loops back to the head.
- **Dynamic Array:** `dispatchedInbox_` stores delivered notifications.

### 8. `src/TrustGraph.cpp`
- **Adjacency-List Graph + Recursive DFS:** `UserGraphVertex` + `TrustEdgeNode` models buyer–seller transactions; `dfsTrustRec()` powers `computeSellerTrustScoreDFS()` and `getTrustedNetworkReachDFS()`.
- **Adjacency-List Graph + BFS:** `ItemGraphVertex` + `CoBidEdgeNode` models co-bidding relationships; `runCoBidBFS()` powers `recommendItemsForBidderBFS()` up to 2 hops, sorted with Insertion Sort.

### 9. `src/FileStorage.cpp`
- **Pipe-Delimited File Handling:** Reads and writes `users.txt`, `categories.txt`, `items.txt`, `bids.txt`, `audit_logs.txt`, `notifications.txt`, and `transactions.txt` inside `data/`, and seeds starter accounts/categories/items on first run.
- **Dynamic Arrays:** Temporary buffers when loading `audit_logs.txt` and `transactions.txt`.

### 10. `src/main.cpp`
- **Unified Entry Point & Controller:** Includes the `.cpp` modules directly (no `.h` files needed) and implements `AuctionApp` (Bidder, Seller, and Admin dashboards), plus a dynamic `Transaction*` array.
