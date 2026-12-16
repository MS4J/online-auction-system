// ============================================================================
// File: src/AuctionApp.cpp
// Project: Online Auction Management System (CS-222 DSA Semester Project)
// Role: Top-Level Application Controller, Console UI & Reporting Engine
//
// Coordinates all 8 features & all 10 mandatory DSA structures across
// Bidder, Seller, and Admin role-based dashboards.
// ============================================================================

#include "AuctionApp.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace std;

// Formats currency with 2 decimal places
static string formatPKR(double amount) {
    ostringstream oss;
    oss << fixed << setprecision(2) << amount;
    return oss.str();
}

// Formats remaining seconds into readable "Xd Xh Xm" or "Expired"
static string formatRemainingTime(long long seconds) {
    if (seconds <= 0) {
        return "Expired";
    }
    long long days = seconds / 86400;
    long long hours = (seconds % 86400) / 3600;
    long long mins = (seconds % 3600) / 60;
    long long secs = seconds % 60;

    ostringstream oss;
    if (days > 0) {
        oss << days << "d " << hours << "h";
    } else if (hours > 0) {
        oss << hours << "h " << mins << "m";
    } else if (mins > 0) {
        oss << mins << "m " << secs << "s";
    } else {
        oss << secs << "s";
    }
    return oss.str();
}

// Prints a neat table of auction items
static void printItemTable(const AuctionItem* items, int count) {
    if (items == nullptr || count <= 0) {
        cout << "  (No auction items found.)\n";
        return;
    }

    long long nowTs = getCurrentTimestamp();
    cout << "\n----------------------------------------------------------------------------------------------------\n";
    cout << left
         << setw(5)  << "ID"
         << setw(28) << "Title"
         << setw(18) << "Category"
         << setw(14) << "Base (PKR)"
         << setw(14) << "Top Bid"
         << setw(7)  << "Bids"
         << setw(10) << "Time Left"
         << "Status\n";
    cout << "----------------------------------------------------------------------------------------------------\n";

    for (int i = 0; i < count; i++) {
        const AuctionItem& it = items[i];
        string shortTitle = (it.title.length() > 26) ? (it.title.substr(0, 23) + "...") : it.title;
        string shortCat = (it.categoryName.length() > 16) ? (it.categoryName.substr(0, 13) + "...") : it.categoryName;
        string topStr = (it.bidCount > 0) ? formatPKR(it.currentHighestBid) : "-";
        string timeStr = (it.status == AuctionStatus::ACTIVE)
                             ? formatRemainingTime(it.getRemainingSeconds(nowTs))
                             : "-";

        cout << left
             << setw(5)  << it.itemId
             << setw(28) << shortTitle
             << setw(18) << shortCat
             << setw(14) << formatPKR(it.basePrice)
             << setw(14) << topStr
             << setw(7)  << it.bidCount
             << setw(10) << timeStr
             << auctionStatusToString(it.status) << "\n";
    }
    cout << "----------------------------------------------------------------------------------------------------\n";
}

// ============================================================================
// Constructor & Destructor
// ============================================================================

AuctionApp::AuctionApp(const string& dataDir)
    : storage_(dataDir),
      transactions_(nullptr),
      txCount_(0),
      txCapacity_(32),
      nextTransactionId_(1),
      currentUser_(nullptr),
      isRunning_(false) {
    transactions_ = new Transaction[txCapacity_];
}

AuctionApp::~AuctionApp() {
    delete[] transactions_;
    transactions_ = nullptr;
    txCount_ = 0;
    txCapacity_ = 0;
}

// ============================================================================
// Internal Transaction Array & Synchronization Helpers
// ============================================================================

void AuctionApp::resizeTransactions(int newCapacity) {
    if (newCapacity <= txCapacity_) {
        return;
    }
    Transaction* newBuf = new Transaction[newCapacity];
    for (int i = 0; i < txCount_; i++) {
        newBuf[i] = transactions_[i];
    }
    delete[] transactions_;
    transactions_ = newBuf;
    txCapacity_ = newCapacity;
}

void AuctionApp::appendTransaction(const Transaction& tx) {
    if (txCount_ >= txCapacity_) {
        resizeTransactions(txCapacity_ * 2);
    }
    transactions_[txCount_++] = tx;
    if (tx.transactionId >= nextTransactionId_) {
        nextTransactionId_ = tx.transactionId + 1;
    }
}

Transaction* AuctionApp::findTransactionById(int transactionId) {
    for (int i = 0; i < txCount_; i++) {
        if (transactions_[i].transactionId == transactionId) {
            return &transactions_[i];
        }
    }
    return nullptr;
}

void AuctionApp::syncFeaturedTickerFromCatalog() {
    AuctionItem* activeItems = nullptr;
    int activeCount = itemCatalog_.getActiveItems(activeItems);
    for (int i = 0; i < activeCount; i++) {
        if (activeItems[i].isFeatured) {
            double displayPrice = (activeItems[i].bidCount > 0)
                                      ? activeItems[i].currentHighestBid
                                      : activeItems[i].basePrice;
            notificationQueue_.upsertFeaturedItem(activeItems[i].itemId,
                                                  activeItems[i].title,
                                                  displayPrice);
        }
    }
    delete[] activeItems;
}

void AuctionApp::recordCoBidsForNewBid(int bidderId, int newItemId) {
    Bid* userBids = nullptr;
    int count = bidHistory_.getUserBidHistory(bidderId, userBids);
    for (int i = 0; i < count; i++) {
        if (!userBids[i].isRetracted && userBids[i].itemId != newItemId) {
            trustGraph_.recordCoBiddingRelation(newItemId, userBids[i].itemId, 1);
        }
    }
    delete[] userBids;
}

// ============================================================================
// Console Input Helpers (EOF-Safe)
// ============================================================================

string AuctionApp::readLineInput(const string& prompt) const {
    cout << prompt;
    string line;
    if (!getline(cin, line)) {
        return "";
    }
    if (!line.empty() && line[line.length() - 1] == '\r') {
        line.erase(line.length() - 1);
    }
    return line;
}

int AuctionApp::readIntInput(const string& prompt) const {
    while (true) {
        if (!cin.good()) {
            return -1;
        }
        string line = readLineInput(prompt);
        if (!cin.good() && line.empty()) {
            return -1;
        }
        try {
            size_t pos = 0;
            int value = stoi(line, &pos);
            if (pos > 0) {
                return value;
            }
        } catch (...) {
        }
        cout << "  Invalid number. Please enter an integer.\n";
    }
}

double AuctionApp::readDoubleInput(const string& prompt) const {
    while (true) {
        if (!cin.good()) {
            return -1.0;
        }
        string line = readLineInput(prompt);
        if (!cin.good() && line.empty()) {
            return -1.0;
        }
        try {
            size_t pos = 0;
            double value = stod(line, &pos);
            if (pos > 0) {
                return value;
            }
        } catch (...) {
        }
        cout << "  Invalid amount. Please enter a numeric value.\n";
    }
}

// ============================================================================
// Core Application Lifecycle: initialize, run, saveAll, Closing & Reports
// ============================================================================

bool AuctionApp::initialize() {
    storage_.initializeOrSeedCoreData(userManager_, categoryTree_, itemCatalog_);
    storage_.loadBidState(bidHistory_, biddingEngine_);

    // Load saved completed transactions
    txCount_ = 0;
    nextTransactionId_ = 1;
    Transaction* loadedTxs = nullptr;
    int loadedTxCount = storage_.loadTransactions(loadedTxs);
    for (int i = 0; i < loadedTxCount; i++) {
        appendTransaction(loadedTxs[i]);
    }
    delete[] loadedTxs;

    // Load saved notifications
    storage_.loadNotificationState(notificationQueue_);

    // Rebuild TrustGraph & Co-Bidding recommendation network from history
    Bid* allBids = nullptr;
    int totalBids = bidHistory_.exportAllBids(allBids);
    trustGraph_.rebuildFromData(transactions_, txCount_, allBids, totalBids);
    delete[] allBids;

    // Sync Seller trust scores via recursive DFS
    User* allUsers = nullptr;
    int userCount = userManager_.exportAllUsers(allUsers);
    for (int i = 0; i < userCount; i++) {
        if (allUsers[i].role == UserRole::SELLER) {
            double score = trustGraph_.computeSellerTrustScoreDFS(allUsers[i].userId);
            userManager_.updateTrustScore(allUsers[i].userId, score);
        }
    }
    delete[] allUsers;

    // Populate Circular Linked List Featured Ticker & sweep any expired auctions
    syncFeaturedTickerFromCatalog();
    processExpiredAuctions();
    return true;
}

bool AuctionApp::saveAll() const {
    bool ok = true;
    ok = storage_.saveUsers(userManager_) && ok;
    ok = storage_.saveCategories(categoryTree_) && ok;
    ok = storage_.saveItems(itemCatalog_) && ok;
    ok = storage_.saveBidState(bidHistory_) && ok;
    ok = storage_.saveTransactions(transactions_, txCount_) && ok;
    ok = storage_.saveNotificationState(notificationQueue_) && ok;
    return ok;
}

int AuctionApp::processExpiredAuctions() {
    AuctionItem* expired = nullptr;
    int expiredCount = itemCatalog_.getExpiredActiveItems(getCurrentTimestamp(), expired);

    // Enqueue expired item IDs into Circular Array Queue (ClosingArrayQueue)
    for (int i = 0; i < expiredCount; i++) {
        notificationQueue_.enqueueClosingAuction(expired[i].itemId);
    }
    delete[] expired;

    // Dequeue in FIFO order and finalize each auction
    int closedCount = 0;
    int closingItemId = -1;
    while (notificationQueue_.dequeueClosingAuction(closingItemId)) {
        if (finalizeAuctionById(closingItemId, nullptr)) {
            closedCount++;
        }
    }
    return closedCount;
}

bool AuctionApp::finalizeAuctionById(int itemId, string* outSummary) {
    AuctionItem* item = itemCatalog_.findById(itemId);
    if (item == nullptr || item->status != AuctionStatus::ACTIVE) {
        if (outSummary != nullptr) {
            *outSummary = "Auction #" + to_string(itemId) + " is not eligible for closing.";
        }
        return false;
    }

    Bid winningBid;
    bool hasWinner = biddingEngine_.extractWinningBid(itemId, winningBid);

    itemCatalog_.markAuctionClosed(itemId);
    notificationQueue_.removeFeaturedItem(itemId);

    // Notify any watchers that the auction has closed
    int* watchers = nullptr;
    int watcherCount = notificationQueue_.getWatchersForItem(itemId, watchers);
    for (int i = 0; i < watcherCount; i++) {
        if (!hasWinner || watchers[i] != winningBid.bidderId) {
            notificationQueue_.enqueueNotification(
                watchers[i],
                itemId,
                NotificationType::INFO,
                "Watched auction '" + item->title + "' (#" + to_string(itemId) + ") has closed.");
        }
    }
    delete[] watchers;
    notificationQueue_.clearWatchersForItem(itemId);

    if (hasWinner) {
        long long nowTs = getCurrentTimestamp();
        Transaction tx(nextTransactionId_++,
                       item->itemId,
                       item->title,
                       item->sellerId,
                       item->sellerUsername,
                       winningBid.bidderId,
                       winningBid.bidderUsername,
                       winningBid.amount,
                       nowTs,
                       false,
                       "");
        appendTransaction(tx);

        // Update TrustGraph & refresh Seller DFS trust score
        trustGraph_.recordCompletedTransaction(tx.buyerId, tx.sellerId, tx.finalPrice, false);
        double updatedTrust = trustGraph_.computeSellerTrustScoreDFS(tx.sellerId);
        userManager_.updateTrustScore(tx.sellerId, updatedTrust);

        // Enqueue FIFO notifications to winner and seller
        notificationQueue_.enqueueNotification(
            tx.buyerId,
            item->itemId,
            NotificationType::AUCTION_WON,
            "Congratulations! You won '" + item->title + "' for PKR " + formatPKR(tx.finalPrice) + ".");

        notificationQueue_.enqueueNotification(
            tx.sellerId,
            item->itemId,
            NotificationType::AUCTION_SOLD,
            "Your item '" + item->title + "' sold to @" + tx.buyerUsername +
            " for PKR " + formatPKR(tx.finalPrice) + ".");

        bidHistory_.recordAdminAuditEvent(
            tx.buyerId,
            tx.buyerUsername,
            item->itemId,
            winningBid.bidId,
            "AUCTION_CLOSED_SOLD",
            tx.finalPrice,
            "Winner determined via Max-Heap; Transaction #" + to_string(tx.transactionId));

        if (outSummary != nullptr) {
            *outSummary = "Auction #" + to_string(item->itemId) + " ('" + item->title +
                          "') SOLD to @" + tx.buyerUsername + " for PKR " + formatPKR(tx.finalPrice) + ".";
        }
    } else {
        notificationQueue_.enqueueNotification(
            item->sellerId,
            item->itemId,
            NotificationType::AUCTION_EXPIRED,
            "Your auction '" + item->title + "' closed with 0 bids.");

        bidHistory_.recordAdminAuditEvent(
            item->sellerId,
            item->sellerUsername,
            item->itemId,
            -1,
            "AUCTION_CLOSED_NO_BIDS",
            0.0,
            "Closed with no bids");

        if (outSummary != nullptr) {
            *outSummary = "Auction #" + to_string(item->itemId) + " ('" + item->title +
                          "') closed with 0 bids.";
        }
    }

    notificationQueue_.dispatchPendingNotifications();
    saveAll();
    return true;
}

string AuctionApp::generateSystemReport() const {
    User* users = nullptr;
    int userCount = userManager_.exportAllUsers(users);
    int bidders = 0, sellers = 0, admins = 0, suspended = 0;
    for (int i = 0; i < userCount; i++) {
        if (users[i].role == UserRole::BIDDER) bidders++;
        else if (users[i].role == UserRole::SELLER) sellers++;
        else if (users[i].role == UserRole::ADMIN) admins++;
        if (users[i].status == UserStatus::SUSPENDED) suspended++;
    }
    delete[] users;

    AuctionItem* items = nullptr;
    int itemCount = itemCatalog_.exportAllItems(items);
    int activeItems = 0, closedItems = 0, flaggedItems = 0, cancelledItems = 0;
    for (int i = 0; i < itemCount; i++) {
        if (items[i].status == AuctionStatus::ACTIVE) activeItems++;
        else if (items[i].status == AuctionStatus::CLOSED) closedItems++;
        else if (items[i].status == AuctionStatus::FLAGGED) flaggedItems++;
        else if (items[i].status == AuctionStatus::CANCELLED) cancelledItems++;
    }

    // Sort items by current highest bid descending using Merge Sort O(n log n)
    if (itemCount > 1) {
        itemCatalog_.mergeSort(items, itemCount, ItemSortField::CURRENT_HIGHEST_BID, false);
    }

    double totalVolume = 0.0;
    int disputedTx = 0;
    for (int i = 0; i < txCount_; i++) {
        totalVolume += transactions_[i].finalPrice;
        if (transactions_[i].isDisputed) {
            disputedTx++;
        }
    }

    ostringstream oss;
    oss << "\n============================================================\n";
    oss << "         ONLINE AUCTION SYSTEM — ADMIN SUMMARY REPORT       \n";
    oss << "============================================================\n";
    oss << "Generated At      : " << formatTimestamp(getCurrentTimestamp()) << "\n";
    oss << "------------------------------------------------------------\n";
    oss << "USERS             : " << userCount
        << " (Bidders: " << bidders << ", Sellers: " << sellers
        << ", Admins: " << admins << ", Suspended: " << suspended << ")\n";
    oss << "CATEGORIES        : " << categoryTree_.getCategoryCount()
        << " (Tree Height: " << categoryTree_.getTreeHeight() << ")\n";
    oss << "AUCTION LISTINGS  : " << itemCount
        << " (Active: " << activeItems << ", Closed: " << closedItems
        << ", Flagged: " << flaggedItems << ", Cancelled: " << cancelledItems << ")\n";
    oss << "BIDS RECORDED     : " << bidHistory_.getTotalBidCount()
        << " (Audit Entries: " << bidHistory_.getAuditLogCount() << ")\n";
    oss << "TRANSACTIONS      : " << txCount_
        << " | Total Volume: PKR " << formatPKR(totalVolume)
        << " | Disputed: " << disputedTx << "\n";
    oss << "TRUST GRAPH       : " << trustGraph_.getUserVertexCount()
        << " User Vertices, " << trustGraph_.getItemVertexCount() << " Item Vertices\n";
    oss << "------------------------------------------------------------\n";
    oss << "TOP ITEMS BY CURRENT HIGHEST BID (Merge Sort O(n log n)):\n";

    int topLimit = (itemCount < 5) ? itemCount : 5;
    if (topLimit == 0) {
        oss << "  (No listings available.)\n";
    } else {
        for (int i = 0; i < topLimit; i++) {
            oss << "  " << (i + 1) << ". [#" << items[i].itemId << "] " << items[i].title
                << " | Top Bid: PKR " << formatPKR(items[i].currentHighestBid)
                << " | Bids: " << items[i].bidCount
                << " | Status: " << auctionStatusToString(items[i].status) << "\n";
        }
    }
    oss << "============================================================\n";

    delete[] items;
    return oss.str();
}

void AuctionApp::run() {
    isRunning_ = true;
    while (isRunning_ && cin.good()) {
        processExpiredAuctions();
        if (currentUser_ == nullptr) {
            showWelcomeMenu();
        } else if (currentUser_->role == UserRole::BIDDER) {
            showBidderDashboard();
        } else if (currentUser_->role == UserRole::SELLER) {
            showSellerDashboard();
        } else if (currentUser_->role == UserRole::ADMIN) {
            showAdminDashboard();
        }
    }
    saveAll();
}

// ============================================================================
// Welcome Menu (Login, Registration, Password Recovery)
// ============================================================================

void AuctionApp::showWelcomeMenu() {
    cout << "\n============================================================\n";
    cout << "          ONLINE AUCTION MANAGEMENT SYSTEM (CS-222)         \n";
    cout << "============================================================\n";
    cout << "  1. Login\n";
    cout << "  2. Register New Account (Bidder / Seller)\n";
    cout << "  3. Recover Forgotten Password\n";
    cout << "  0. Save & Exit\n";
    cout << "------------------------------------------------------------\n";
    cout << "  Demo Logins -> Admin: admin/admin123 | Seller: ali_seller/pass1234\n";
    cout << "                 Bidder: hamza_bidder/pass1234\n";

    int choice = readIntInput("Select option: ");
    if (!cin.good()) {
        isRunning_ = false;
        return;
    }

    switch (choice) {
        case 1:
            handleLogin();
            break;
        case 2:
            handleRegistration();
            break;
        case 3:
            handlePasswordRecovery();
            break;
        case 0:
            isRunning_ = false;
            cout << "Saving all records and exiting. Goodbye!\n";
            break;
        default:
            cout << "Invalid choice. Please try again.\n";
            break;
    }
}

void AuctionApp::handleLogin() {
    cout << "\n--- User Login (O(1) Hash Map Lookup) ---\n";
    string username = readLineInput("Username: ");
    string password = readLineInput("Password: ");

    string err;
    User* user = userManager_.login(username, password, &err);
    if (user == nullptr) {
        cout << "Login failed: " << err << "\n";
        return;
    }

    currentUser_ = user;
    cout << "Welcome, " << currentUser_->fullName
         << " (" << roleToString(currentUser_->role) << ")!\n";
}

void AuctionApp::handleRegistration() {
    cout << "\n--- Register New Account ---\n";
    cout << "Select Role: 1 = Bidder (Buyer), 2 = Seller (Auctioneer)\n";
    int roleChoice = readIntInput("Role choice: ");
    if (roleChoice != 1 && roleChoice != 2) {
        cout << "Registration cancelled: invalid role selection.\n";
        return;
    }

    UserRole role = (roleChoice == 2) ? UserRole::SELLER : UserRole::BIDDER;
    string username = readLineInput("Username (min 3 chars): ");
    string password = readLineInput("Password (min 4 chars): ");
    string fullName = readLineInput("Full Name: ");
    string email = readLineInput("Email: ");
    string secQ = readLineInput("Security Question (for password recovery): ");
    string secA = readLineInput("Security Answer: ");

    User created;
    string err;
    if (!userManager_.registerUser(username, password, fullName, email, secQ, secA,
                                   role, &created, &err)) {
        cout << "Registration failed: " << err << "\n";
        return;
    }

    saveAll();
    cout << "Account created! Your User ID is #" << created.userId
         << ". You can now log in as @" << created.username << ".\n";
}

void AuctionApp::handlePasswordRecovery() {
    cout << "\n--- Password Recovery ---\n";
    string username = readLineInput("Enter your username: ");
    string question;
    if (!userManager_.getSecurityQuestion(username, question)) {
        cout << "Account not found.\n";
        return;
    }

    cout << "Security Question: " << question << "\n";
    string answer = readLineInput("Your Answer: ");
    string newPassword = readLineInput("New Password (min 4 chars): ");

    string err;
    if (!userManager_.recoverPassword(username, answer, newPassword, &err)) {
        cout << "Password reset failed: " << err << "\n";
        return;
    }

    saveAll();
    cout << "Password updated successfully! You may now log in.\n";
}

// ============================================================================
// 1. Bidder (Buyer) Dashboard — Req 1.1 to 1.7
// ============================================================================

void AuctionApp::showBidderDashboard() {
    notificationQueue_.dispatchPendingNotifications();
    int unread = notificationQueue_.getUnreadCountForUser(currentUser_->userId);

    cout << "\n============================================================\n";
    cout << "  BIDDER DASHBOARD — " << currentUser_->fullName
         << " (@" << currentUser_->username << ")  [Unread Alerts: " << unread << "]\n";
    cout << "============================================================\n";

    // Display next rotating banner from Circular Linked List
    int featuredId = -1;
    string banner;
    if (notificationQueue_.nextFeaturedBanner(featuredId, banner)) {
        cout << "  >>> " << banner << "\n";
        cout << "------------------------------------------------------------\n";
    }

    cout << "  1. Browse Category Hierarchy Tree & Items\n";
    cout << "  2. Search, Filter & Sort Active Auctions (Merge/Insertion/Bubble Sort)\n";
    cout << "  3. Place a Live Bid (Max-Heap Highest Bid Engine)\n";
    cout << "  4. View Bid History (Doubly Linked List Forward / Backward)\n";
    cout << "  5. Retract / Undo My Most Recent Bid (Array Undo Stack)\n";
    cout << "  6. Manage My Watchlist (Singly Linked List)\n";
    cout << "  7. View Recommended Auctions (TrustGraph BFS)\n";
    cout << "  8. View Notifications Inbox (FIFO Linked-List Queue)\n";
    cout << "  0. Logout\n";

    int choice = readIntInput("Select option: ");
    if (!cin.good()) {
        isRunning_ = false;
        return;
    }

    switch (choice) {
        case 1: handleBrowseCategories(); break;
        case 2: handleSearchFilterSortItems(); break;
        case 3: handlePlaceBid(); break;
        case 4: handleViewBidHistory(); break;
        case 5: handleRetractRecentBid(); break;
        case 6: handleBidderWatchlist(); break;
        case 7: handleBidderRecommendations(); break;
        case 8: handleViewNotifications(); break;
        case 0:
            currentUser_ = nullptr;
            cout << "Logged out.\n";
            break;
        default:
            cout << "Invalid choice.\n";
            break;
    }
}

void AuctionApp::handleBrowseCategories() {
    cout << "\n--- Auction Category Hierarchy (Recursive Tree Traversal) ---\n";
    cout << categoryTree_.formatCategoryTree();

    int catId = readIntInput("Enter Category ID to view active items (0 for all): ");
    AuctionItem* results = nullptr;
    int count = itemCatalog_.filterItems(&categoryTree_, catId, -1.0, -1.0, true, results);
    if (catId > 0) {
        cout << "Category Path: " << categoryTree_.getCategoryPath(catId) << "\n";
    }
    printItemTable(results, count);
    delete[] results;
}

void AuctionApp::handleSearchFilterSortItems() {
    cout << "\n--- Search, Filter & Multi-Criteria Sorting ---\n";
    cout << "  1. Keyword Search\n";
    cout << "  2. Filter by Category & Price Range\n";
    cout << "  3. Binary Search by Exact Item ID (Recursive O(log n))\n";
    int mode = readIntInput("Choose mode: ");

    if (mode == 3) {
        int targetId = readIntInput("Enter Item ID to search: ");
        AuctionItem* allItems = nullptr;
        int n = itemCatalog_.exportAllItems(allItems);
        itemCatalog_.mergeSort(allItems, n, ItemSortField::ITEM_ID, true);
        int idx = itemCatalog_.binarySearchById(allItems, n, targetId);
        if (idx >= 0) {
            printItemTable(&allItems[idx], 1);
        } else {
            cout << "Item #" << targetId << " not found.\n";
        }
        delete[] allItems;
        return;
    }

    AuctionItem* results = nullptr;
    int count = 0;

    if (mode == 1) {
        string kw = readLineInput("Enter keyword (leave blank for all active): ");
        count = itemCatalog_.searchByKeyword(kw, results, true);
    } else if (mode == 2) {
        cout << categoryTree_.formatCategoryTree();
        int catId = readIntInput("Category ID (0 for any): ");
        double minP = readDoubleInput("Minimum Price (-1 for no min): ");
        double maxP = readDoubleInput("Maximum Price (-1 for no max): ");
        count = itemCatalog_.filterItems(&categoryTree_, catId, minP, maxP, true, results);
    } else {
        cout << "Invalid selection.\n";
        return;
    }

    if (count > 1) {
        cout << "\nSort Criterion: 1=Effective Price, 2=Base Price, 3=Highest Bid, 4=Remaining Time, 5=Bid Count\n";
        int fieldChoice = readIntInput("Field: ");
        ItemSortField field = ItemSortField::EFFECTIVE_PRICE;
        if (fieldChoice == 2) field = ItemSortField::BASE_PRICE;
        else if (fieldChoice == 3) field = ItemSortField::CURRENT_HIGHEST_BID;
        else if (fieldChoice == 4) field = ItemSortField::REMAINING_TIME;
        else if (fieldChoice == 5) field = ItemSortField::BID_COUNT;

        cout << "Sort Algorithm: 1=Merge Sort O(n log n), 2=Insertion Sort O(n^2), 3=Bubble Sort O(n^2)\n";
        int algoChoice = readIntInput("Algorithm: ");
        SortAlgorithm algo = SortAlgorithm::MERGE_SORT;
        if (algoChoice == 2) algo = SortAlgorithm::INSERTION_SORT;
        else if (algoChoice == 3) algo = SortAlgorithm::BUBBLE_SORT;

        int orderChoice = readIntInput("Order (1=Ascending, 2=Descending): ");
        bool ascending = (orderChoice != 2);

        itemCatalog_.sortItems(results, count, algo, field, ascending);
    }

    printItemTable(results, count);
    delete[] results;
}

void AuctionApp::handlePlaceBid() {
    AuctionItem* active = nullptr;
    int activeCount = itemCatalog_.getActiveItems(active);
    printItemTable(active, activeCount);
    delete[] active;

    int itemId = readIntInput("Enter Item ID to bid on (0 to cancel): ");
    if (itemId <= 0) {
        return;
    }

    AuctionItem* item = itemCatalog_.findById(itemId);
    if (item == nullptr) {
        cout << "Item #" << itemId << " not found.\n";
        return;
    }

    cout << "Selected: " << item->title << " | Base: PKR " << formatPKR(item->basePrice);
    if (item->bidCount > 0) {
        cout << " | Current Highest: PKR " << formatPKR(item->currentHighestBid)
             << " (by @" << item->leadingBidderUsername << ")";
    }
    cout << "\n";

    double amount = readDoubleInput("Enter your bid amount (PKR): ");
    Bid createdBid;
    int prevLeaderId = -1;
    string err;

    if (!biddingEngine_.placeBid(*item, currentUser_->userId, currentUser_->username,
                                 amount, createdBid, prevLeaderId, &err)) {
        cout << "Bid rejected: " << err << "\n";
        return;
    }

    // Record in Doubly Linked List, Array Undo Stack, and Linked-List Audit Stack
    bidHistory_.recordBid(createdBid, true);

    // Update Co-Bidding Graph edges for BFS recommendations
    recordCoBidsForNewBid(currentUser_->userId, item->itemId);

    // Update Circular Ticker price if item is featured
    if (item->isFeatured) {
        notificationQueue_.upsertFeaturedItem(item->itemId, item->title, item->currentHighestBid);
    }

    // Notify previous highest bidder via FIFO NotificationQueue
    if (prevLeaderId > 0) {
        notificationQueue_.enqueueNotification(
            prevLeaderId,
            item->itemId,
            NotificationType::OUTBID,
            "You have been outbid on '" + item->title + "'! New highest bid: PKR " +
            formatPKR(createdBid.amount) + " by @" + currentUser_->username + ".");
        notificationQueue_.dispatchPendingNotifications();
    }

    saveAll();
    cout << "Bid #" << createdBid.bidId << " placed successfully! You are now leading with PKR "
         << formatPKR(createdBid.amount) << ".\n";
}

void AuctionApp::handleViewBidHistory() {
    cout << "\n--- Bid History (Doubly Linked List) ---\n";
    cout << "  1. My Personal Bidding History (Newest First)\n";
    cout << "  2. Item Bid History — Forward Chronological (head -> tail)\n";
    cout << "  3. Item Bid History — Reverse Chronological (tail -> head)\n";
    int choice = readIntInput("Choose option: ");

    Bid* bids = nullptr;
    int count = 0;
    if (choice == 1) {
        count = bidHistory_.getUserBidHistory(currentUser_->userId, bids);
    } else if (choice == 2 || choice == 3) {
        int itemId = readIntInput("Enter Item ID: ");
        count = (choice == 2) ? bidHistory_.getItemHistoryForward(itemId, bids)
                              : bidHistory_.getItemHistoryBackward(itemId, bids);
    } else {
        cout << "Invalid choice.\n";
        return;
    }

    if (count == 0) {
        cout << "  (No bids recorded.)\n";
        return;
    }

    cout << "\n--------------------------------------------------------------------------------\n";
    cout << left << setw(7) << "BidID" << setw(8) << "ItemID" << setw(16) << "Bidder"
         << setw(15) << "Amount (PKR)" << setw(22) << "Timestamp" << "State\n";
    cout << "--------------------------------------------------------------------------------\n";
    for (int i = 0; i < count; i++) {
        cout << left
             << setw(7)  << bids[i].bidId
             << setw(8)  << bids[i].itemId
             << setw(16) << bids[i].bidderUsername
             << setw(15) << formatPKR(bids[i].amount)
             << setw(22) << formatTimestamp(bids[i].timestamp)
             << (bids[i].isRetracted ? "RETRACTED" : "ACTIVE") << "\n";
    }
    cout << "--------------------------------------------------------------------------------\n";
    delete[] bids;
}

void AuctionApp::handleRetractRecentBid() {
    int itemId = readIntInput("Enter Item ID to retract your most recent bid: ");
    AuctionItem* item = itemCatalog_.findById(itemId);
    if (item == nullptr) {
        cout << "Item #" << itemId << " not found.\n";
        return;
    }
    if (item->status != AuctionStatus::ACTIVE) {
        cout << "Cannot retract bids on a closed or inactive auction.\n";
        return;
    }

    Bid retracted;
    string err;
    if (!bidHistory_.retractMostRecentBid(currentUser_->userId, itemId, retracted, &err)) {
        cout << "Retract failed: " << err << "\n";
        return;
    }

    Bid newTop;
    biddingEngine_.removeRetractedBidAndSyncItem(*item, retracted.bidId, &newTop);

    if (item->isFeatured) {
        double displayPrice = (item->bidCount > 0) ? item->currentHighestBid : item->basePrice;
        notificationQueue_.upsertFeaturedItem(item->itemId, item->title, displayPrice);
    }

    if (item->bidCount > 0 && item->leadingBidderId > 0 &&
        item->leadingBidderId != currentUser_->userId) {
        notificationQueue_.enqueueNotification(
            item->leadingBidderId,
            item->itemId,
            NotificationType::INFO,
            "A higher bid was retracted on '" + item->title +
            "'. You are back in the lead at PKR " + formatPKR(item->currentHighestBid) + "!");
        notificationQueue_.dispatchPendingNotifications();
    }

    saveAll();
    cout << "Retracted Bid #" << retracted.bidId << " (PKR " << formatPKR(retracted.amount) << ").\n";
    if (item->bidCount > 0) {
        cout << "Restored highest bid: PKR " << formatPKR(item->currentHighestBid)
             << " by @" << item->leadingBidderUsername << ".\n";
    } else {
        cout << "No remaining bids on this item; price reset to Base Price PKR "
             << formatPKR(item->basePrice) << ".\n";
    }
}

void AuctionApp::handleBidderWatchlist() {
    cout << "\n--- Watchlist (Singly Linked List) ---\n";
    cout << "  1. View My Watched Items\n";
    cout << "  2. Add Item to Watchlist\n";
    cout << "  3. Remove Item from Watchlist\n";
    int choice = readIntInput("Choose option: ");

    if (choice == 1) {
        int* ids = nullptr;
        int count = notificationQueue_.getWatchlistItems(currentUser_->userId, ids);
        if (count == 0) {
            cout << "  Your watchlist is empty.\n";
        } else {
            AuctionItem* watched = new AuctionItem[count];
            int valid = 0;
            for (int i = 0; i < count; i++) {
                const AuctionItem* it = itemCatalog_.findById(ids[i]);
                if (it != nullptr) {
                    watched[valid++] = *it;
                }
            }
            printItemTable(watched, valid);
            delete[] watched;
            delete[] ids;
        }
    } else if (choice == 2) {
        int itemId = readIntInput("Enter Item ID to watch: ");
        if (itemCatalog_.findById(itemId) == nullptr) {
            cout << "Item not found.\n";
            return;
        }
        if (notificationQueue_.addToWatchlist(currentUser_->userId, itemId)) {
            cout << "Item #" << itemId << " added to your watchlist.\n";
        } else {
            cout << "Item #" << itemId << " is already in your watchlist.\n";
        }
    } else if (choice == 3) {
        int itemId = readIntInput("Enter Item ID to remove: ");
        if (notificationQueue_.removeFromWatchlist(currentUser_->userId, itemId)) {
            cout << "Removed item #" << itemId << " from watchlist.\n";
        } else {
            cout << "Item #" << itemId << " was not in your watchlist.\n";
        }
    }
}

void AuctionApp::handleBidderRecommendations() {
    cout << "\n--- Personalized Recommendations (TrustGraph BFS) ---\n";
    Bid* allBids = nullptr;
    int totalBids = bidHistory_.exportAllBids(allBids);

    int* recIds = nullptr;
    int recCount = trustGraph_.recommendItemsForBidderBFS(
        currentUser_->userId, allBids, totalBids, 5, recIds);
    delete[] allBids;

    if (recCount == 0) {
        cout << "  Not enough co-bidding data for your account yet.\n";
        cout << "  Showing top active auctions instead:\n";
        AuctionItem* active = nullptr;
        int n = itemCatalog_.getActiveItems(active);
        itemCatalog_.mergeSort(active, n, ItemSortField::BID_COUNT, false);
        printItemTable(active, (n < 5) ? n : 5);
        delete[] active;
        return;
    }

    AuctionItem* recItems = new AuctionItem[recCount];
    int valid = 0;
    for (int i = 0; i < recCount; i++) {
        const AuctionItem* it = itemCatalog_.findById(recIds[i]);
        if (it != nullptr && it->status == AuctionStatus::ACTIVE) {
            recItems[valid++] = *it;
        }
    }
    printItemTable(recItems, valid);
    delete[] recItems;
    delete[] recIds;
}

void AuctionApp::handleViewNotifications() {
    cout << "\n--- Notifications Inbox (FIFO Linked-List Queue) ---\n";
    Notification* unread = nullptr;
    int unreadCount = notificationQueue_.getUnreadForUser(currentUser_->userId, unread, true);
    if (unreadCount > 0) {
        cout << "New Unread Notifications (" << unreadCount << "):\n";
        for (int i = 0; i < unreadCount; i++) {
            cout << "  * [" << notificationTypeToString(unread[i].type) << "] "
                 << unread[i].message << " (" << formatTimestamp(unread[i].timestamp) << ")\n";
        }
        saveAll();
    } else {
        cout << "No new unread notifications.\n";
    }
    delete[] unread;

    Notification* all = nullptr;
    int total = notificationQueue_.getAllForUser(currentUser_->userId, all);
    if (total > 0) {
        cout << "\nAll Notifications History (" << total << "):\n";
        for (int i = total - 1; i >= 0; i--) {
            cout << "  #" << all[i].notificationId
                 << " [" << notificationTypeToString(all[i].type) << "] "
                 << all[i].message << "\n";
        }
    }
    delete[] all;
}

// ============================================================================
// 2. Seller (Auctioneer) Dashboard — Req 2.1 to 2.4
// ============================================================================

void AuctionApp::showSellerDashboard() {
    notificationQueue_.dispatchPendingNotifications();
    int unread = notificationQueue_.getUnreadCountForUser(currentUser_->userId);
    double trust = trustGraph_.computeSellerTrustScoreDFS(currentUser_->userId);

    cout << "\n============================================================\n";
    cout << "  SELLER DASHBOARD — " << currentUser_->fullName
         << " (@" << currentUser_->username << ")\n";
    cout << "  DFS Trust Score: " << formatPKR(trust) << "/100"
         << "  |  Unread Alerts: " << unread << "\n";
    cout << "============================================================\n";
    cout << "  1. Create New Auction Listing\n";
    cout << "  2. Update or Cancel Existing Listing\n";
    cout << "  3. Monitor My Listings & Current Leading Bidders\n";
    cout << "  4. Finalize / Close an Active Auction Now\n";
    cout << "  5. View Completed Sales & Trust Network (DFS)\n";
    cout << "  6. View Notifications Inbox\n";
    cout << "  0. Logout\n";

    int choice = readIntInput("Select option: ");
    if (!cin.good()) {
        isRunning_ = false;
        return;
    }

    switch (choice) {
        case 1: handleCreateListing(); break;
        case 2: handleUpdateOrCancelListing(); break;
        case 3: handleMonitorSellerListings(); break;
        case 4: handleManualCloseAuction(); break;
        case 5: handleSellerTransactionsAndTrust(); break;
        case 6: handleViewNotifications(); break;
        case 0:
            currentUser_ = nullptr;
            cout << "Logged out.\n";
            break;
        default:
            cout << "Invalid choice.\n";
            break;
    }
}

void AuctionApp::handleCreateListing() {
    cout << "\n--- Create New Auction Listing ---\n";
    cout << categoryTree_.formatCategoryTree();

    int catId = readIntInput("Select Category ID: ");
    const CategoryNode* catNode = categoryTree_.findCategoryById(catId);
    if (catNode == nullptr || catId <= 0) {
        cout << "Invalid category ID.\n";
        return;
    }

    string title = readLineInput("Item Title: ");
    string desc = readLineInput("Item Description: ");
    double basePrice = readDoubleInput("Starting Base Price (PKR): ");
    int hours = readIntInput("Auction Duration (hours): ");
    int featChoice = readIntInput("Feature in Live Ticker? (1=Yes, 0=No): ");
    bool isFeatured = (featChoice == 1);

    string err;
    int newId = itemCatalog_.createListing(title,
                                           desc,
                                           catId,
                                           catNode->data.name,
                                           currentUser_->userId,
                                           currentUser_->username,
                                           basePrice,
                                           (long long)hours * 3600,
                                           isFeatured,
                                           &err);
    if (newId < 0) {
        cout << "Could not create listing: " << err << "\n";
        return;
    }

    if (isFeatured) {
        notificationQueue_.upsertFeaturedItem(newId, title, basePrice);
    }

    saveAll();
    cout << "Listing created! Item ID is #" << newId
         << " under '" << categoryTree_.getCategoryPath(catId) << "'.\n";
}

void AuctionApp::handleUpdateOrCancelListing() {
    handleMonitorSellerListings();
    cout << "  1. Update Listing Details\n";
    cout << "  2. Cancel Listing\n";
    int action = readIntInput("Choose action: ");
    int itemId = readIntInput("Enter Item ID: ");

    string err;
    if (action == 1) {
        string newTitle = readLineInput("New Title (blank to keep current): ");
        string newDesc = readLineInput("New Description (blank to keep current): ");
        double newBase = readDoubleInput("New Base Price (0 to keep current): ");
        int extraHrs = readIntInput("Extend Duration by hours (0 for none): ");
        if (itemCatalog_.updateListing(itemId, currentUser_->userId, newTitle, newDesc,
                                       newBase, (long long)extraHrs * 3600, &err)) {
            saveAll();
            cout << "Listing #" << itemId << " updated successfully.\n";
        } else {
            cout << "Update failed: " << err << "\n";
        }
    } else if (action == 2) {
        if (itemCatalog_.cancelListing(itemId, currentUser_->userId, &err)) {
            notificationQueue_.removeFeaturedItem(itemId);
            saveAll();
            cout << "Listing #" << itemId << " cancelled.\n";
        } else {
            cout << "Cancel failed: " << err << "\n";
        }
    }
}

void AuctionApp::handleMonitorSellerListings() {
    cout << "\n--- My Auction Listings ---\n";
    AuctionItem* mine = nullptr;
    int count = itemCatalog_.getItemsBySeller(currentUser_->userId, mine);
    printItemTable(mine, count);

    for (int i = 0; i < count; i++) {
        if (mine[i].bidCount > 0) {
            cout << "  Item #" << mine[i].itemId << " Leading Bidder: @"
                 << mine[i].leadingBidderUsername << " with PKR "
                 << formatPKR(mine[i].currentHighestBid) << "\n";
        }
    }
    delete[] mine;
}

void AuctionApp::handleManualCloseAuction() {
    handleMonitorSellerListings();
    int itemId = readIntInput("Enter Active Item ID to finalize/close now (0 to cancel): ");
    if (itemId <= 0) {
        return;
    }

    AuctionItem* item = itemCatalog_.findById(itemId);
    if (item == nullptr || item->sellerId != currentUser_->userId) {
        cout << "You can only close your own listings.\n";
        return;
    }

    string summary;
    if (finalizeAuctionById(itemId, &summary)) {
        cout << summary << "\n";
    } else {
        cout << "Close failed: " << summary << "\n";
    }
}

void AuctionApp::handleSellerTransactionsAndTrust() {
    cout << "\n--- Completed Sales & Seller Trust Network (DFS) ---\n";
    double score = trustGraph_.computeSellerTrustScoreDFS(currentUser_->userId);
    int* partners = nullptr;
    int partnerCount = trustGraph_.getTrustedNetworkReachDFS(currentUser_->userId, partners);

    cout << "Computed DFS Trust Score : " << formatPKR(score) << " / 100.00\n";
    cout << "Connected Network Reach  : " << partnerCount << " user(s)\n";
    delete[] partners;

    int found = 0;
    for (int i = 0; i < txCount_; i++) {
        if (transactions_[i].sellerId == currentUser_->userId) {
            const Transaction& tx = transactions_[i];
            cout << "  Tx #" << tx.transactionId << " | Item #" << tx.itemId
                 << " (" << tx.itemTitle << ") | Buyer: @" << tx.buyerUsername
                 << " | Price: PKR " << formatPKR(tx.finalPrice)
                 << " | " << (tx.isDisputed ? ("DISPUTED: " + tx.disputeNote) : "COMPLETED")
                 << "\n";
            found++;
        }
    }
    if (found == 0) {
        cout << "  (No completed sales yet.)\n";
    }
}

// ============================================================================
// 3. Admin (System Manager) Dashboard — Req 3.1 to 3.4
// ============================================================================

void AuctionApp::showAdminDashboard() {
    cout << "\n============================================================\n";
    cout << "  ADMIN DASHBOARD — " << currentUser_->fullName
         << " (@" << currentUser_->username << ")\n";
    cout << "============================================================\n";
    cout << "  1. Manage Users (View / Verify / Suspend / Activate / Delete)\n";
    cout << "  2. Moderate Auction Listings (Flag / Approve / Remove)\n";
    cout << "  3. Manage Category Hierarchy Tree (Add / Remove Subtree)\n";
    cout << "  4. Inspect Bid & System Audit Trail (Linked-List Stack LIFO)\n";
    cout << "  5. Review & Resolve Transaction Disputes\n";
    cout << "  6. Generate System-Wide Summary Report\n";
    cout << "  0. Logout\n";

    int choice = readIntInput("Select option: ");
    if (!cin.good()) {
        isRunning_ = false;
        return;
    }

    switch (choice) {
        case 1: handleAdminManageUsers(); break;
        case 2: handleAdminModerateListings(); break;
        case 3: handleAdminCategoryManagement(); break;
        case 4: handleAdminAuditLogs(); break;
        case 5: handleAdminResolveDisputes(); break;
        case 6: handleAdminSystemReports(); break;
        case 0:
            currentUser_ = nullptr;
            cout << "Logged out.\n";
            break;
        default:
            cout << "Invalid choice.\n";
            break;
    }
}

void AuctionApp::handleAdminManageUsers() {
    User* users = nullptr;
    int count = userManager_.exportAllUsers(users);
    cout << "\n--- Registered Users (" << count << ") ---\n";
    cout << left << setw(5) << "ID" << setw(16) << "Username" << setw(20) << "Full Name"
         << setw(9) << "Role" << setw(11) << "Status" << setw(10) << "Verified" << "Trust\n";
    cout << "----------------------------------------------------------------------------\n";
    for (int i = 0; i < count; i++) {
        cout << left
             << setw(5)  << users[i].userId
             << setw(16) << users[i].username
             << setw(20) << users[i].fullName
             << setw(9)  << roleToString(users[i].role)
             << setw(11) << userStatusToString(users[i].status)
             << setw(10) << (users[i].isVerified ? "YES" : "NO")
             << formatPKR(users[i].trustScore) << "\n";
    }
    delete[] users;

    cout << "\nActions: 1=Verify, 2=Suspend, 3=Activate, 4=Delete, 0=Back\n";
    int action = readIntInput("Action: ");
    if (action == 0) return;

    int targetId = readIntInput("Target User ID: ");
    string err;
    bool ok = false;
    if (action == 1) ok = userManager_.verifyUser(targetId);
    else if (action == 2) ok = userManager_.suspendUser(targetId);
    else if (action == 3) ok = userManager_.activateUser(targetId);
    else if (action == 4) ok = userManager_.deleteUser(targetId, &err);

    if (ok) {
        saveAll();
        cout << "User action completed successfully.\n";
    } else {
        cout << "Action failed" << (err.empty() ? "." : (": " + err)) << "\n";
    }
}

void AuctionApp::handleAdminModerateListings() {
    AuctionItem* all = nullptr;
    int count = itemCatalog_.exportAllItems(all);
    printItemTable(all, count);
    delete[] all;

    cout << "Actions: 1=Flag Listing, 2=Approve Flagged Listing, 3=Permanently Remove, 0=Back\n";
    int action = readIntInput("Action: ");
    if (action == 0) return;

    int itemId = readIntInput("Target Item ID: ");
    string err;
    bool ok = false;
    if (action == 1) {
        ok = itemCatalog_.flagListing(itemId, &err);
        if (ok) notificationQueue_.removeFeaturedItem(itemId);
    } else if (action == 2) {
        ok = itemCatalog_.approveFlaggedListing(itemId, &err);
    } else if (action == 3) {
        ok = itemCatalog_.removeListingByAdmin(itemId, &err);
        if (ok) {
            notificationQueue_.removeFeaturedItem(itemId);
            notificationQueue_.clearWatchersForItem(itemId);
        }
    }

    if (ok) {
        bidHistory_.recordAdminAuditEvent(
            currentUser_->userId, currentUser_->username, itemId, -1,
            (action == 1) ? "LISTING_FLAGGED" : ((action == 2) ? "LISTING_APPROVED" : "LISTING_REMOVED"),
            0.0, "Admin moderation action");
        saveAll();
        cout << "Moderation action applied to Item #" << itemId << ".\n";
    } else {
        cout << "Moderation failed: " << err << "\n";
    }
}

void AuctionApp::handleAdminCategoryManagement() {
    cout << "\n--- Category Hierarchy Tree ---\n";
    cout << categoryTree_.formatCategoryTree();
    cout << "Actions: 1=Add Category/Subcategory, 2=Remove Category Subtree, 0=Back\n";
    int action = readIntInput("Action: ");

    string err;
    if (action == 1) {
        int parentId = readIntInput("Parent Category ID (0 for top-level): ");
        string name = readLineInput("Category Name: ");
        string desc = readLineInput("Description: ");
        int id = categoryTree_.addCategory(parentId, name, desc, &err);
        if (id > 0) {
            saveAll();
            cout << "Created Category #" << id << " (" << categoryTree_.getCategoryPath(id) << ").\n";
        } else {
            cout << "Failed: " << err << "\n";
        }
    } else if (action == 2) {
        int catId = readIntInput("Category ID to delete (including subcategories): ");
        if (categoryTree_.removeCategorySubtree(catId, &err)) {
            saveAll();
            cout << "Category subtree #" << catId << " removed.\n";
        } else {
            cout << "Failed: " << err << "\n";
        }
    }
}

void AuctionApp::handleAdminAuditLogs() {
    cout << "\n--- Bid & System Audit Trail (Linked-List Stack — Most Recent First) ---\n";
    AuditLogEntry* logs = nullptr;
    int count = bidHistory_.exportAllAuditLogs(logs);
    if (count == 0) {
        cout << "  (Audit trail is empty.)\n";
        return;
    }

    int limit = (count < 25) ? count : 25;
    for (int i = 0; i < limit; i++) {
        const AuditLogEntry& e = logs[i];
        cout << "  [Log #" << e.logId << "] " << formatTimestamp(e.timestamp)
             << " | " << e.action << " | @" << e.username
             << " | Item #" << e.itemId << " | PKR " << formatPKR(e.amount)
             << " | " << e.details << "\n";
    }
    delete[] logs;
}

void AuctionApp::handleAdminResolveDisputes() {
    cout << "\n--- Transactions & Dispute Resolution ---\n";
    if (txCount_ == 0) {
        cout << "  (No completed transactions yet.)\n";
        return;
    }

    for (int i = 0; i < txCount_; i++) {
        const Transaction& t = transactions_[i];
        cout << "  Tx #" << t.transactionId << " | Item #" << t.itemId << " (" << t.itemTitle << ")"
             << " | Seller: @" << t.sellerUsername << " -> Buyer: @" << t.buyerUsername
             << " | PKR " << formatPKR(t.finalPrice)
             << " | " << (t.isDisputed ? ("DISPUTED (" + t.disputeNote + ")") : "OK") << "\n";
    }

    cout << "Actions: 1=Flag Transaction as Disputed, 2=Resolve Dispute, 0=Back\n";
    int action = readIntInput("Action: ");
    if (action != 1 && action != 2) return;

    int txId = readIntInput("Transaction ID: ");
    Transaction* tx = findTransactionById(txId);
    if (tx == nullptr) {
        cout << "Transaction #" << txId << " not found.\n";
        return;
    }

    if (action == 1 && !tx->isDisputed) {
        string note = readLineInput("Dispute reason: ");
        tx->isDisputed = true;
        tx->disputeNote = note;
        trustGraph_.markTransactionDisputed(tx->buyerId, tx->sellerId);
        double score = trustGraph_.computeSellerTrustScoreDFS(tx->sellerId);
        userManager_.updateTrustScore(tx->sellerId, score);
        bidHistory_.recordAdminAuditEvent(
            currentUser_->userId, currentUser_->username, tx->itemId, -1,
            "DISPUTE_OPENED", tx->finalPrice, "Tx #" + to_string(tx->transactionId) + ": " + note);
        saveAll();
        cout << "Dispute opened. Seller trust score updated to " << formatPKR(score) << ".\n";
    } else if (action == 2 && tx->isDisputed) {
        string resolution = readLineInput("Resolution note: ");
        tx->isDisputed = false;
        tx->disputeNote = "Resolved: " + resolution;
        trustGraph_.resolveTransactionDispute(tx->buyerId, tx->sellerId);
        double score = trustGraph_.computeSellerTrustScoreDFS(tx->sellerId);
        userManager_.updateTrustScore(tx->sellerId, score);
        bidHistory_.recordAdminAuditEvent(
            currentUser_->userId, currentUser_->username, tx->itemId, -1,
            "DISPUTE_RESOLVED", tx->finalPrice, "Tx #" + to_string(tx->transactionId) + ": " + resolution);
        saveAll();
        cout << "Dispute resolved. Seller trust score updated to " << formatPKR(score) << ".\n";
    } else {
        cout << "Transaction state already matches that action.\n";
    }
}

void AuctionApp::handleAdminSystemReports() {
    cout << generateSystemReport();
}
