# Online Auction Management System — CS-222 DSA Semester Project

A console-based **Online Auction Management System** built from scratch in **C++17** using custom Data Structures and Algorithms (zero STL containers such as `std::vector`, `std::map`, `std::list`, `std::stack`, `std::queue`, `std::priority_queue`, or `std::sort`).

- **Course:** CS-222-F26 (Data Structures & Algorithms)
- **Institution:** Ghulam Ishaq Khan Institute of Engineering Sciences and Technology (GIKI)
- **Instructor:** Said Nabi
- **Class & Section:** BS (SE/CySec) – Batch 35 – (F-25 Intake)
- **Language / Standard:** C++17 (`g++ -std=c++17`)

---

## Group Members

| Name | Registration # |
|------|----------------|
| Muhammad Sufyan | 2025629 |
| Hammad Ahmed | 2025255 |
| Hammad Tayyab | 2025256 |

---

## User Roles & System Features

### 3 Role-Based Dashboards
1. **Bidder (Buyer):** Register, log in, recover forgotten password, browse category tree, search/filter/sort active listings, place live bids, inspect personal & item bid history (chronological forward/backward), retract recent bids, manage watchlists, view personalized item recommendations, and read win/outbid alerts.
2. **Seller (Auctioneer):** Register/log in, create/update/cancel auction listings (base price, category, duration, featured ticker toggle), monitor live leading bidders, finalize/close active auctions early, view completed sales, and monitor computed trust score.
3. **Admin (System Manager):** Log in, view/verify/suspend/activate/delete user accounts, flag/approve/remove listings, add/remove categories in the hierarchy tree, inspect the LIFO bid & system audit trail, open/resolve transaction disputes, and generate system-wide summary reports.

### 8 Core Features
1. User Registration, Login & Role Management
2. Auction Item Listing & Category Hierarchy
3. Live Bidding & Real-Time Highest Bid Tracking
4. Bid History, Retract/Undo & Audit Trail
5. Item Search, Filtering & Multi-Criteria Sorting
6. Automated Auction Closing, Winner Determination & Notification Queue
7. Seller-Buyer Trust Network & Item Recommendation Engine
8. Persistent File Storage & System Reporting

---

## Project Structure

```text
├── include/
│   ├── Models.h              # Shared plain structs, enum class types, time & file-sanitization helpers
│   ├── UserManager.h         # Custom separate-chaining Hash Map for user accounts & auth
│   ├── CategoryTree.h        # General N-ary Tree (First-Child / Next-Sibling) + Recursion
│   ├── ItemCatalog.h         # Dynamic Array + ID Hash Map + Merge/Insertion/Bubble Sort + Binary Search
│   ├── BiddingEngine.h       # Per-item Array-based Binary Max-Heap (Priority Queue) + Hash Map
│   ├── BidHistory.h          # Doubly Linked List + Array Stack (Undo) + Linked-List Stack (Audit Trail)
│   ├── NotificationQueue.h   # Circular Array Queue + Linked-List Queue + Singly LL + Circular LL
│   ├── TrustGraph.h          # Adjacency-List Graphs + Recursive DFS (Trust) + BFS (Recommendations)
│   ├── FileStorage.h         # Pipe-delimited ('|') File I/O & demo data seeding
│   └── AuctionApp.h          # Top-level application controller, console dashboards & reports
├── src/                      # Matching C++17 implementations (using namespace std;) + main.cpp
├── data/                     # Persistent text files (users, categories, items, bids, transactions, notifications, audit_logs)
└── docs/                     # Project documentation, Coding Matrix, screenshots & final PDF
```

---

## Required DSA Concepts Checklist

- [x] **Arrays** (dynamic resizing arrays for catalogs, heaps, stacks, circular queues, transactions, sorting & searching)
- [x] **Linked Lists** (Singly, Doubly, and Circular linked lists)
- [x] **Stacks & Queues** (both Array-based and Linked-List-based implementations)
- [x] **Recursion** (N-ary tree operations, Merge Sort, Binary Search, Graph DFS)
- [x] **Sorting Algorithms** (Merge Sort, Insertion Sort, Bubble Sort)
- [x] **Trees & Graphs** (General N-ary Category Tree + Adjacency-List Trust & Co-Bidding Graphs with BFS/DFS)
- [x] **Hash Maps** (Separate Chaining with Polynomial Rolling Hash & Modulo Hash)
- [x] **File Handling** (Persistent pipe-delimited `data/*.txt` storage with delimiter sanitization)
- [x] **Classes with Nodes** (11 dedicated custom Node structs across modules)
- [x] **Time Complexity Analysis** (Big-O documented per concept below)

---

## DSA Concepts & Where Used

| # | DSA Concept | Where Used (Files, Classes & Node Structs) | Core Time Complexity | Space |
|---|---|---|---|---|
| 1 | **Hash Maps** (Separate Chaining) | `UserManager` (`UserHashNode`, `hashUsername`), `ItemCatalog` (`ItemIndexNode`, `findById`), `BiddingEngine` (`ItemHeapBucketNode`) | `O(1)` avg lookup/insert; `O(n)` worst chain | `O(N + B)` |
| 2 | **Dynamic Resizing Arrays** | `ItemCatalog::items_`, `MaxBidHeap`, `BidUndoArrayStack`, `ClosingArrayQueue`, `NotificationQueue::dispatchedInbox_`, `AuctionApp::transactions_`, `FileStorage` | `O(1)` index, `O(1)` amortized append, `O(n)` resize/delete | `O(N)` |
| 3 | **General N-ary Tree (LCRS) & Recursion** | `CategoryTree` (`CategoryNode`: `parent`, `firstChild`, `nextSibling`, 8 recursive helpers), plus recursive Merge Sort, Binary Search & DFS | `O(N)` search/display, `O(K)` subtree collect, `O(H)` path | `O(N)` + `O(H)` stack |
| 4 | **Binary Max-Heap (Priority Queue)** | `MaxBidHeap` in `BiddingEngine` (`BiddingEngine.h/.cpp`: `push`, `peekMax`, `extractMax`, `removeBidById`) | `O(1)` peek max, `O(log m)` push/extract, `O(m)` remove-by-ID | `O(m)` per item |
| 5 | **Linked Lists (Singly, Doubly & Circular)** | **Singly:** `WatchlistSinglyList` (`WatchlistNode`), hash/graph chains · **Doubly:** `BidHistory` (`BidHistoryNode`: forward & reverse) · **Circular:** `FeaturedCircularList` (`FeaturedTickerNode`) | `O(1)` head/tail insert & ticker step; `O(n)` search/filter | `O(N)` |
| 6 | **Stacks (Array & Linked List)** | `BidUndoArrayStack` (bid retraction/undo) & `AuditLinkedListStack` (`AuditStackNode`, Admin LIFO audit trail) in `BidHistory` | `O(1)` push/pop/peek; `O(K)` multi-user undo search | `O(N)` |
| 7 | **Queues (Circular Array & Linked List)** | `ClosingArrayQueue` (expired auction closing) & `AlertLinkedListQueue` (`AlertQueueNode`, FIFO alerts) in `NotificationQueue`, plus BFS queue in `TrustGraph` | `O(1)` dequeue & linked enqueue; `O(Q)` dedup check | `O(Q)` |
| 8 | **Sorting (Merge, Insertion, Bubble) & Binary Search** | `ItemCatalog` (`mergeSort`, `insertionSort`, `bubbleSort`, `sortItems`, recursive `binarySearchById`) | Merge `O(n log n)`, Insertion `O(n^2)`/`O(n)`, Bubble `O(n^2)`, BinSearch `O(log n)` | Merge `O(n)`, others `O(1)` |
| 9 | **Adjacency-List Graphs + DFS & BFS** | `TrustGraph` (`TrustEdgeNode` buyer–seller trust via recursive DFS + `CoBidEdgeNode` item co-bidding via BFS) | `O(V + E)` DFS & BFS | `O(V + E)` |
| 10 | **File Handling (`\|`-Delimited) & Node Classes** | `FileStorage` (`data/users.txt`, `categories.txt`, `items.txt`, `bids.txt`, `transactions.txt`, `notifications.txt`, `audit_logs.txt`) + 11 custom Node structs | `O(N)` load & save | `O(N)` on disk |

---

## Build & Run

### Windows (PowerShell / MSYS2 MinGW `g++`)
```powershell
g++ -std=c++17 -Wall -Wextra -Iinclude src/main.cpp src/UserManager.cpp src/CategoryTree.cpp src/ItemCatalog.cpp src/FileStorage.cpp src/BiddingEngine.cpp src/BidHistory.cpp src/NotificationQueue.cpp src/TrustGraph.cpp src/AuctionApp.cpp -o auction_app.exe
.\auction_app.exe
```

### Linux / macOS
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o auction_app
./auction_app
```

---

## Seeded Demo Accounts (First Run)

When `data/` is empty, `FileStorage::initializeOrSeedCoreData()` automatically creates 14 default categories, 6 starter auction listings, and 5 demo accounts:

| Role | Username | Password | Security Answer |
|------|----------|----------|-----------------|
| **Admin** | `admin` | `admin123` | `GIKI` |
| **Seller** | `ali_seller` | `pass1234` | `Islamabad` |
| **Seller** | `sara_auctions` | `pass1234` | `Milo` |
| **Bidder** | `hamza_bidder` | `pass1234` | `Blue` |
| **Bidder** | `ayesha_buyer` | `pass1234` | `March` |
