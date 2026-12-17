#include "Models.cpp"
#include "BidHistory.cpp"
#include "BiddingEngine.cpp"
#include "CategoryTree.cpp"
#include "FileStorage.cpp"
#include "ItemCatalog.cpp"
#include "NotificationQueue.cpp"
#include "UserManager.cpp"

static string formatRemainingTime(long long seconds) {
    if (seconds <= 0) return "Expired";
    long long d = seconds / 86400, h = (seconds % 86400) / 3600, m = (seconds % 3600) / 60, s = seconds % 60;
    ostringstream oss;
    if (d > 0) oss << d << "d " << h << "h";
    else if (h > 0) oss << h << "h " << m << "m";
    else if (m > 0) oss << m << "m " << s << "s";
    else oss << s << "s";
    return oss.str();
}

static void printItemTable(const AuctionItem* items, int count) {
    if (!items || count <= 0) {
        cout << "  (No auction items found.)\n";
        return;
    }
    long long now = getCurrentTimestamp();
    cout << "\n----------------------------------------------------------------------------------------------------\n";
    cout << left << setw(5) << "ID" << setw(28) << "Title" << setw(18) << "Category"
         << setw(14) << "Base (PKR)" << setw(14) << "Top Bid" << setw(7) << "Bids"
         << setw(10) << "Time Left" << "Status\n";
    cout << "----------------------------------------------------------------------------------------------------\n";
    for (int i = 0; i < count; i++) {
        const AuctionItem& it = items[i];
        string title = (it.title.length() > 26) ? (it.title.substr(0, 23) + "...") : it.title;
        string cat = (it.categoryName.length() > 16) ? (it.categoryName.substr(0, 13) + "...") : it.categoryName;
        string topStr = (it.bidCount > 0) ? formatMoney(it.currentHighestBid) : "-";
        string timeStr = (it.status == AuctionStatus::ACTIVE) ? formatRemainingTime(it.getRemainingSeconds(now)) : "-";
        cout << left << setw(5) << it.itemId << setw(28) << title << setw(18) << cat
             << setw(14) << formatMoney(it.basePrice) << setw(14) << topStr << setw(7) << it.bidCount
             << setw(10) << timeStr << auctionStatusToString(it.status) << "\n";
    }
    cout << "----------------------------------------------------------------------------------------------------\n";
}

class AuctionApp {
private:
    UserManager userManager_;
    CategoryTree categoryTree_;
    ItemCatalog itemCatalog_;
    BiddingEngine biddingEngine_;
    BidHistory bidHistory_;
    NotificationQueue notificationQueue_;
    FileStorage storage_;

    Transaction* transactions_;
    int txCount_;
    int txCapacity_;
    int nextTransactionId_;

    User* currentUser_;
    bool isRunning_;
    string statusMsg_;

    void appendTransaction(const Transaction& tx) {
        if (txCount_ >= txCapacity_) growArray(transactions_, txCount_, txCapacity_);
        transactions_[txCount_++] = tx;
        if (tx.transactionId >= nextTransactionId_) nextTransactionId_ = tx.transactionId + 1;
    }

    Transaction* findTransactionById(int id) {
        for (int i = 0; i < txCount_; i++) {
            if (transactions_[i].transactionId == id) return &transactions_[i];
        }
        return nullptr;
    }

    void syncFeaturedTickerFromCatalog() {
        AuctionItem* active = nullptr;
        int n = itemCatalog_.getActiveItems(active);
        for (int i = 0; i < n; i++) {
            if (active[i].isFeatured) {
                double p = (active[i].bidCount > 0) ? active[i].currentHighestBid : active[i].basePrice;
                notificationQueue_.upsertFeaturedItem(active[i].itemId, active[i].title, p);
            }
        }
        delete[] active;
    }

    double computeSellerTrustScore(int sellerId, int* outPartnerCount = nullptr) const {
        int* partners = (txCount_ > 0) ? new int[txCount_] : nullptr;
        int partnerCount = 0, okDeals = 0, dispDeals = 0;

        for (int i = 0; i < txCount_; i++) {
            if (transactions_[i].sellerId != sellerId) continue;
            if (transactions_[i].isDisputed) dispDeals++;
            else okDeals++;
            if (transactions_[i].buyerId > 0 && !arrayContains(partners, partnerCount, transactions_[i].buyerId)) {
                partners[partnerCount++] = transactions_[i].buyerId;
            }
        }
        delete[] partners;
        if (outPartnerCount) *outPartnerCount = partnerCount;

        double score = 85.0 + (okDeals * 3.0) + (partnerCount * 1.5) - (dispDeals * 20.0);
        if (score < 0.0) score = 0.0;
        if (score > 100.0) score = 100.0;
        return score;
    }

    int recommendItemsForBidder(int bidderId, const Bid* allBids, int bidCount,
                                int maxResults, int*& outItemIds) const {
        outItemIds = nullptr;
        if (bidderId <= 0 || !allBids || bidCount <= 0 || maxResults <= 0) return 0;

        int* myItems = new int[bidCount];
        int myItemCount = 0;
        for (int i = 0; i < bidCount; i++) {
            if (!allBids[i].isRetracted && allBids[i].bidderId == bidderId &&
                allBids[i].itemId > 0 && !arrayContains(myItems, myItemCount, allBids[i].itemId)) {
                myItems[myItemCount++] = allBids[i].itemId;
            }
        }
        if (myItemCount == 0) { delete[] myItems; return 0; }

        int* coBidders = new int[bidCount];
        int coBidderCount = 0;
        for (int i = 0; i < bidCount; i++) {
            if (!allBids[i].isRetracted && allBids[i].bidderId > 0 &&
                allBids[i].bidderId != bidderId &&
                arrayContains(myItems, myItemCount, allBids[i].itemId) &&
                !arrayContains(coBidders, coBidderCount, allBids[i].bidderId)) {
                coBidders[coBidderCount++] = allBids[i].bidderId;
            }
        }

        int* candIds = new int[bidCount];
        int* candScores = new int[bidCount];
        int candCount = 0;
        for (int i = 0; i < bidCount; i++) {
            if (allBids[i].isRetracted || allBids[i].itemId <= 0) continue;
            if (!arrayContains(coBidders, coBidderCount, allBids[i].bidderId)) continue;
            if (arrayContains(myItems, myItemCount, allBids[i].itemId)) continue;

            int found = -1;
            for (int k = 0; k < candCount; k++) {
                if (candIds[k] == allBids[i].itemId) { found = k; break; }
            }
            if (found >= 0) candScores[found]++;
            else {
                candIds[candCount] = allBids[i].itemId;
                candScores[candCount] = 1;
                candCount++;
            }
        }

        for (int i = 1; i < candCount; i++) {
            int id = candIds[i], sc = candScores[i], j = i - 1;
            while (j >= 0 && candScores[j] < sc) {
                candIds[j + 1] = candIds[j];
                candScores[j + 1] = candScores[j];
                j--;
            }
            candIds[j + 1] = id;
            candScores[j + 1] = sc;
        }

        int count = (candCount < maxResults) ? candCount : maxResults;
        if (count > 0) {
            outItemIds = new int[count];
            for (int i = 0; i < count; i++) outItemIds[i] = candIds[i];
        }

        delete[] candScores;
        delete[] candIds;
        delete[] coBidders;
        delete[] myItems;
        return count;
    }

    string readLineInput(const string& prompt) const {
        cout << prompt;
        string line;
        if (!getline(cin, line)) return "";
        if (!line.empty() && line.back() == '\r') line.pop_back();
        return line;
    }

    int readIntInput(const string& prompt) const {
        while (cin.good()) {
            string line = readLineInput(prompt);
            if (!cin.good() && line.empty()) return -1;
            try {
                size_t pos = 0;
                int val = stoi(line, &pos);
                if (pos > 0) return val;
            } catch (...) {}
            cout << "  Invalid number. Please enter an integer.\n";
        }
        return -1;
    }

    double readDoubleInput(const string& prompt) const {
        while (cin.good()) {
            string line = readLineInput(prompt);
            if (!cin.good() && line.empty()) return -1.0;
            try {
                size_t pos = 0;
                double val = stod(line, &pos);
                if (pos > 0) return val;
            } catch (...) {}
            cout << "  Invalid amount. Please enter a numeric value.\n";
        }
        return -1.0;
    }

public:
    AuctionApp(const string& dataDir = "data")
        : storage_(dataDir), txCount_(0), txCapacity_(32), nextTransactionId_(1),
          currentUser_(nullptr), isRunning_(false) {
        transactions_ = new Transaction[txCapacity_];
    }

    ~AuctionApp() { delete[] transactions_; }

    void initialize() {
        storage_.initializeOrSeedCoreData(userManager_, categoryTree_, itemCatalog_);
        storage_.loadBidState(bidHistory_, biddingEngine_);

        Transaction* loadedTxs = nullptr;
        int loadedCount = storage_.loadTransactions(loadedTxs);
        for (int i = 0; i < loadedCount; i++) appendTransaction(loadedTxs[i]);
        delete[] loadedTxs;

        storage_.loadNotificationState(notificationQueue_);

        User* users = nullptr;
        int userCount = userManager_.exportAllUsers(users);
        for (int i = 0; i < userCount; i++) {
            if (users[i].role == UserRole::SELLER) {
                userManager_.updateTrustScore(users[i].userId, computeSellerTrustScore(users[i].userId));
            }
        }
        delete[] users;

        syncFeaturedTickerFromCatalog();
        processExpiredAuctions();
    }

    void saveAll() const {
        storage_.saveUsers(userManager_);
        storage_.saveCategories(categoryTree_);
        storage_.saveItems(itemCatalog_);
        storage_.saveBidState(bidHistory_);
        storage_.saveTransactions(transactions_, txCount_);
        storage_.saveNotificationState(notificationQueue_);
    }

    int processExpiredAuctions() {
        AuctionItem* expired = nullptr;
        int count = itemCatalog_.getExpiredActiveItems(getCurrentTimestamp(), expired);
        for (int i = 0; i < count; i++) notificationQueue_.enqueueClosingAuction(expired[i].itemId);
        delete[] expired;

        int closed = 0, itemId = -1;
        while (notificationQueue_.dequeueClosingAuction(itemId)) {
            if (finalizeAuctionById(itemId)) closed++;
        }
        return closed;
    }

    bool finalizeAuctionById(int itemId, string* outSummary = nullptr) {
        AuctionItem* item = itemCatalog_.findById(itemId);
        if (!item || item->status != AuctionStatus::ACTIVE) {
            return failMsg(outSummary, "Auction #" + to_string(itemId) + " is not eligible for closing.");
        }

        Bid winBid;
        bool hasWinner = biddingEngine_.extractWinningBid(itemId, winBid);
        itemCatalog_.markAuctionClosed(itemId);
        notificationQueue_.removeFeaturedItem(itemId);

        int* watchers = nullptr;
        int watcherCount = notificationQueue_.getWatchersForItem(itemId, watchers);
        for (int i = 0; i < watcherCount; i++) {
            if (!hasWinner || watchers[i] != winBid.bidderId) {
                notificationQueue_.enqueueNotification(
                    watchers[i], itemId, NotificationType::INFO,
                    "Watched auction '" + item->title + "' (#" + to_string(itemId) + ") has closed.");
            }
        }
        delete[] watchers;
        notificationQueue_.clearWatchersForItem(itemId);

        if (hasWinner) {
            Transaction tx{nextTransactionId_++, item->itemId, item->title, item->sellerId, item->sellerUsername,
                           winBid.bidderId, winBid.bidderUsername, winBid.amount, getCurrentTimestamp(), false, ""};
            appendTransaction(tx);
            userManager_.updateTrustScore(tx.sellerId, computeSellerTrustScore(tx.sellerId));

            notificationQueue_.enqueueNotification(
                tx.buyerId, item->itemId, NotificationType::AUCTION_WON,
                "Congratulations! You won '" + item->title + "' for PKR " + formatMoney(tx.finalPrice) + ".");
            notificationQueue_.enqueueNotification(
                tx.sellerId, item->itemId, NotificationType::AUCTION_SOLD,
                "Your item '" + item->title + "' sold to @" + tx.buyerUsername + " for PKR " + formatMoney(tx.finalPrice) + ".");
            bidHistory_.recordAdminAuditEvent(
                tx.buyerId, tx.buyerUsername, item->itemId, winBid.bidId, "AUCTION_CLOSED_SOLD",
                tx.finalPrice, "Winner determined via Max-Heap; Transaction #" + to_string(tx.transactionId));
            if (outSummary) {
                *outSummary = "Auction #" + to_string(item->itemId) + " ('" + item->title +
                              "') SOLD to @" + tx.buyerUsername + " for PKR " + formatMoney(tx.finalPrice) + ".";
            }
        } else {
            notificationQueue_.enqueueNotification(
                item->sellerId, item->itemId, NotificationType::AUCTION_EXPIRED,
                "Your auction '" + item->title + "' closed with 0 bids.");
            bidHistory_.recordAdminAuditEvent(
                item->sellerId, item->sellerUsername, item->itemId, -1,
                "AUCTION_CLOSED_NO_BIDS", 0.0, "Closed with no bids");
            if (outSummary) {
                *outSummary = "Auction #" + to_string(item->itemId) + " ('" + item->title + "') closed with 0 bids.";
            }
        }

        notificationQueue_.dispatchPendingNotifications();
        saveAll();
        return true;
    }

    void run() {
        isRunning_ = true;
        while (isRunning_ && cin.good()) {
            processExpiredAuctions();
            if (!currentUser_) showWelcomeMenu();
            else if (currentUser_->role == UserRole::BIDDER) showBidderDashboard();
            else if (currentUser_->role == UserRole::SELLER) showSellerDashboard();
            else showAdminDashboard();
        }
        saveAll();
    }

private:
    void showWelcomeMenu() {
        clearScreen();
        cout << "\n============================================================\n";
        cout << "          ONLINE AUCTION MANAGEMENT SYSTEM (CS-222)         \n";
        cout << "============================================================\n";
        if (!statusMsg_.empty()) {
            cout << "  " << statusMsg_ << "\n";
            cout << "------------------------------------------------------------\n";
            statusMsg_.clear();
        }
        cout << "  1. Login\n";
        cout << "  2. Register New Account (Bidder / Seller)\n";
        cout << "  3. Recover Forgotten Password\n";
        cout << "  0. Save & Exit\n";
        cout << "------------------------------------------------------------\n";
        cout << "  Demo Logins -> Admin: admin/admin123 | Seller: ali_seller/pass1234\n";
        cout << "                 Bidder: hamza_bidder/pass1234\n";

        int choice = readIntInput("Select option: ");
        if (!cin.good()) { isRunning_ = false; return; }

        if (choice == 1) handleLogin();
        else if (choice == 2) handleRegistration();
        else if (choice == 3) handlePasswordRecovery();
        else if (choice == 0) { isRunning_ = false; cout << "Saving all records and exiting. Goodbye!\n"; }
        else statusMsg_ = "Invalid choice. Please try again.";
    }

    void handleLogin() {
        cout << "\n--- User Login ---\n";
        string username = readLineInput("Username: ");
        string password = readLineInput("Password: ");
        string err;
        User* user = userManager_.login(username, password, &err);
        if (!user) { statusMsg_ = "Login failed: " + err; return; }
        currentUser_ = user;
        cout << "Welcome, " << currentUser_->fullName << " (" << roleToString(currentUser_->role) << ")!\n";
    }

    void handleRegistration() {
        cout << "\n--- Register New Account ---\n";
        cout << "Select Role: 1 = Bidder (Buyer), 2 = Seller (Auctioneer)\n";
        int roleChoice = readIntInput("Role choice: ");
        if (roleChoice != 1 && roleChoice != 2) {
            statusMsg_ = "Registration cancelled: invalid role selection.";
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
        if (!userManager_.registerUser(username, password, fullName, email, secQ, secA, role, &created, &err)) {
            statusMsg_ = "Registration failed: " + err;
            return;
        }
        saveAll();
        statusMsg_ = "Account created! Your User ID is #" + to_string(created.userId) +
                     ". You can now log in as @" + created.username + ".";
    }

    void handlePasswordRecovery() {
        cout << "\n--- Password Recovery ---\n";
        string username = readLineInput("Enter your username: ");
        string question;
        if (!userManager_.getSecurityQuestion(username, question)) {
            statusMsg_ = "Account not found.";
            return;
        }
        cout << "Security Question: " << question << "\n";
        string answer = readLineInput("Your Answer: ");
        string newPassword = readLineInput("New Password (min 4 chars): ");
        string err;
        if (!userManager_.recoverPassword(username, answer, newPassword, &err)) {
            statusMsg_ = "Password reset failed: " + err;
            return;
        }
        saveAll();
        statusMsg_ = "Password updated successfully! You may now log in.";
    }

    void showBidderDashboard() {
        notificationQueue_.dispatchPendingNotifications();
        int unread = notificationQueue_.getUnreadCountForUser(currentUser_->userId);

        cout << "\n============================================================\n";
        cout << "  BIDDER DASHBOARD — " << currentUser_->fullName
             << " (@" << currentUser_->username << ")  [Unread Alerts: " << unread << "]\n";
        cout << "============================================================\n";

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
        cout << "  7. View Recommended Auctions (Co-Bidding Match)\n";
        cout << "  8. View Notifications Inbox (FIFO Linked-List Queue)\n";
        cout << "  0. Logout\n";

        int choice = readIntInput("Select option: ");
        if (!cin.good()) { isRunning_ = false; return; }
        switch (choice) {
            case 1: handleBrowseCategories(); break;
            case 2: handleSearchFilterSortItems(); break;
            case 3: handlePlaceBid(); break;
            case 4: handleViewBidHistory(); break;
            case 5: handleRetractRecentBid(); break;
            case 6: handleBidderWatchlist(); break;
            case 7: handleBidderRecommendations(); break;
            case 8: handleViewNotifications(); break;
            case 0: currentUser_ = nullptr; statusMsg_ = "Logged out."; break;
            default: cout << "Invalid choice.\n"; break;
        }
    }

    void handleBrowseCategories() {
        cout << "\n--- Auction Category Hierarchy (Recursive Tree Traversal) ---\n";
        cout << categoryTree_.formatCategoryTree();
        cout << "\nLevel-Order Overview (BFS Queue Traversal):\n";
        cout << categoryTree_.formatCategoryTreeBFS();
        int catId = readIntInput("Enter Category ID to view active items (0 for all): ");
        AuctionItem* results = nullptr;
        int count = itemCatalog_.filterItems(&categoryTree_, catId, -1.0, -1.0, true, results);
        if (catId > 0) cout << "Category Path: " << categoryTree_.getCategoryPath(catId) << "\n";
        printItemTable(results, count);
        delete[] results;
    }

    void handleSearchFilterSortItems() {
        cout << "\n--- Search, Filter & Multi-Criteria Sorting ---\n";
        cout << "  1. Keyword Search\n  2. Filter by Category & Price Range\n";
        cout << "  3. Binary Search by Exact Item ID (Recursive O(log n))\n";
        int mode = readIntInput("Choose mode: ");

        if (mode == 3) {
            int targetId = readIntInput("Enter Item ID to search: ");
            AuctionItem* all = nullptr;
            int n = itemCatalog_.exportAllItems(all);
            itemCatalog_.mergeSort(all, n, ItemSortField::ITEM_ID, true);
            int idx = itemCatalog_.binarySearchById(all, n, targetId);
            if (idx >= 0) printItemTable(&all[idx], 1);
            else cout << "Item #" << targetId << " not found.\n";
            delete[] all;
            return;
        }

        AuctionItem* results = nullptr;
        int count = 0;
        if (mode == 1) {
            count = itemCatalog_.searchByKeyword(readLineInput("Enter keyword (leave blank for all active): "), results, true);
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
            int fChoice = readIntInput("Field: ");
            ItemSortField field = ItemSortField::EFFECTIVE_PRICE;
            if (fChoice == 2) field = ItemSortField::BASE_PRICE;
            else if (fChoice == 3) field = ItemSortField::CURRENT_HIGHEST_BID;
            else if (fChoice == 4) field = ItemSortField::REMAINING_TIME;
            else if (fChoice == 5) field = ItemSortField::BID_COUNT;

            cout << "Sort Algorithm: 1=Merge Sort O(n log n), 2=Insertion Sort O(n^2), 3=Bubble Sort O(n^2)\n";
            int aChoice = readIntInput("Algorithm: ");
            SortAlgorithm algo = SortAlgorithm::MERGE_SORT;
            if (aChoice == 2) algo = SortAlgorithm::INSERTION_SORT;
            else if (aChoice == 3) algo = SortAlgorithm::BUBBLE_SORT;

            bool asc = (readIntInput("Order (1=Ascending, 2=Descending): ") != 2);
            itemCatalog_.sortItems(results, count, algo, field, asc);
        }
        printItemTable(results, count);
        delete[] results;
    }

    void handlePlaceBid() {
        AuctionItem* active = nullptr;
        int n = itemCatalog_.getActiveItems(active);
        printItemTable(active, n);
        delete[] active;

        int itemId = readIntInput("Enter Item ID to bid on (0 to cancel): ");
        if (itemId <= 0) return;
        AuctionItem* item = itemCatalog_.findById(itemId);
        if (!item) { cout << "Item #" << itemId << " not found.\n"; return; }

        cout << "Selected: " << item->title << " | Base: PKR " << formatMoney(item->basePrice);
        if (item->bidCount > 0) {
            cout << " | Current Highest: PKR " << formatMoney(item->currentHighestBid)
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

        bidHistory_.recordBid(createdBid, true);
        if (item->isFeatured) notificationQueue_.upsertFeaturedItem(item->itemId, item->title, item->currentHighestBid);

        if (prevLeaderId > 0) {
            notificationQueue_.enqueueNotification(
                prevLeaderId, item->itemId, NotificationType::OUTBID,
                "You have been outbid on '" + item->title + "'! New highest bid: PKR " +
                formatMoney(createdBid.amount) + " by @" + currentUser_->username + ".");
            notificationQueue_.dispatchPendingNotifications();
        }
        saveAll();
        cout << "Bid #" << createdBid.bidId << " placed successfully! You are now leading with PKR "
             << formatMoney(createdBid.amount) << ".\n";
    }

    void handleViewBidHistory() {
        cout << "\n--- Bid History (Doubly Linked List) ---\n";
        cout << "  1. My Personal Bidding History (Newest First)\n";
        cout << "  2. Item Bid History — Forward Chronological (head -> tail)\n";
        cout << "  3. Item Bid History — Reverse Chronological (tail -> head)\n";
        int choice = readIntInput("Choose option: ");

        Bid* bids = nullptr;
        int count = 0;
        if (choice == 1) count = bidHistory_.getUserBidHistory(currentUser_->userId, bids);
        else if (choice == 2 || choice == 3) {
            int itemId = readIntInput("Enter Item ID: ");
            count = (choice == 2) ? bidHistory_.getItemHistoryForward(itemId, bids)
                                  : bidHistory_.getItemHistoryBackward(itemId, bids);
        } else { cout << "Invalid choice.\n"; return; }

        if (count == 0) { cout << "  (No bids recorded.)\n"; return; }
        cout << "\n--------------------------------------------------------------------------------\n";
        cout << left << setw(7) << "BidID" << setw(8) << "ItemID" << setw(16) << "Bidder"
             << setw(15) << "Amount (PKR)" << setw(22) << "Timestamp" << "State\n";
        cout << "--------------------------------------------------------------------------------\n";
        for (int i = 0; i < count; i++) {
            cout << left << setw(7) << bids[i].bidId << setw(8) << bids[i].itemId
                 << setw(16) << bids[i].bidderUsername << setw(15) << formatMoney(bids[i].amount)
                 << setw(22) << formatTimestamp(bids[i].timestamp)
                 << (bids[i].isRetracted ? "RETRACTED" : "ACTIVE") << "\n";
        }
        cout << "--------------------------------------------------------------------------------\n";
        delete[] bids;
    }

    void handleRetractRecentBid() {
        int itemId = readIntInput("Enter Item ID to retract your most recent bid: ");
        AuctionItem* item = itemCatalog_.findById(itemId);
        if (!item) { cout << "Item #" << itemId << " not found.\n"; return; }
        if (item->status != AuctionStatus::ACTIVE) { cout << "Cannot retract bids on a closed or inactive auction.\n"; return; }

        Bid retracted;
        string err;
        if (!bidHistory_.retractMostRecentBid(currentUser_->userId, itemId, retracted, &err)) {
            cout << "Retract failed: " << err << "\n";
            return;
        }
        biddingEngine_.removeRetractedBidAndSyncItem(*item, retracted.bidId);
        if (item->isFeatured) {
            double p = (item->bidCount > 0) ? item->currentHighestBid : item->basePrice;
            notificationQueue_.upsertFeaturedItem(item->itemId, item->title, p);
        }
        if (item->bidCount > 0 && item->leadingBidderId > 0 && item->leadingBidderId != currentUser_->userId) {
            notificationQueue_.enqueueNotification(
                item->leadingBidderId, item->itemId, NotificationType::INFO,
                "A higher bid was retracted on '" + item->title +
                "'. You are back in the lead at PKR " + formatMoney(item->currentHighestBid) + "!");
            notificationQueue_.dispatchPendingNotifications();
        }
        saveAll();
        cout << "Retracted Bid #" << retracted.bidId << " (PKR " << formatMoney(retracted.amount) << ").\n";
        if (item->bidCount > 0) {
            cout << "Restored highest bid: PKR " << formatMoney(item->currentHighestBid)
                 << " by @" << item->leadingBidderUsername << ".\n";
        } else {
            cout << "No remaining bids on this item; price reset to Base Price PKR " << formatMoney(item->basePrice) << ".\n";
        }
    }

    void handleBidderWatchlist() {
        cout << "\n--- Watchlist (Singly Linked List) ---\n";
        cout << "  1. View My Watched Items\n  2. Add Item to Watchlist\n  3. Remove Item from Watchlist\n";
        int choice = readIntInput("Choose option: ");
        if (choice == 1) {
            int* ids = nullptr;
            int count = notificationQueue_.getWatchlistItems(currentUser_->userId, ids);
            if (count == 0) { cout << "  Your watchlist is empty.\n"; return; }
            AuctionItem* watched = new AuctionItem[count];
            int valid = 0;
            for (int i = 0; i < count; i++) {
                const AuctionItem* it = itemCatalog_.findById(ids[i]);
                if (it) watched[valid++] = *it;
            }
            printItemTable(watched, valid);
            delete[] watched;
            delete[] ids;
        } else if (choice == 2) {
            int id = readIntInput("Enter Item ID to watch: ");
            if (!itemCatalog_.findById(id)) { cout << "Item not found.\n"; return; }
            cout << (notificationQueue_.addToWatchlist(currentUser_->userId, id)
                     ? ("Item #" + to_string(id) + " added to your watchlist.\n")
                     : ("Item #" + to_string(id) + " is already in your watchlist.\n"));
        } else if (choice == 3) {
            int id = readIntInput("Enter Item ID to remove: ");
            cout << (notificationQueue_.removeFromWatchlist(currentUser_->userId, id)
                     ? ("Removed item #" + to_string(id) + " from watchlist.\n")
                     : ("Item #" + to_string(id) + " was not in your watchlist.\n"));
        }
    }

    void handleBidderRecommendations() {
        cout << "\n--- Personalized Recommendations ---\n";
        Bid* allBids = nullptr;
        int totalBids = bidHistory_.exportAllBids(allBids);
        int* recIds = nullptr;
        int recCount = recommendItemsForBidder(currentUser_->userId, allBids, totalBids, 5, recIds);
        delete[] allBids;

        if (recCount == 0) {
            cout << "  Not enough co-bidding data for your account yet.\n  Showing top active auctions instead:\n";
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
            if (it && it->status == AuctionStatus::ACTIVE) recItems[valid++] = *it;
        }
        printItemTable(recItems, valid);
        delete[] recItems;
        delete[] recIds;
    }

    void handleViewNotifications() {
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
                cout << "  #" << all[i].notificationId << " [" << notificationTypeToString(all[i].type)
                     << "] " << all[i].message << "\n";
            }
        }
        delete[] all;
    }

    void showSellerDashboard() {
        notificationQueue_.dispatchPendingNotifications();
        int unread = notificationQueue_.getUnreadCountForUser(currentUser_->userId);
        double trust = computeSellerTrustScore(currentUser_->userId);

        cout << "\n============================================================\n";
        cout << "  SELLER DASHBOARD — " << currentUser_->fullName << " (@" << currentUser_->username << ")\n";
        cout << "  Trust Score: " << formatMoney(trust) << "/100  |  Unread Alerts: " << unread << "\n";
        cout << "============================================================\n";
        cout << "  1. Create New Auction Listing\n  2. Update or Cancel Existing Listing\n";
        cout << "  3. Monitor My Listings & Current Leading Bidders\n  4. Finalize / Close an Active Auction Now\n";
        cout << "  5. View Completed Sales & Trust Score\n  6. View Notifications Inbox\n  0. Logout\n";

        int choice = readIntInput("Select option: ");
        if (!cin.good()) { isRunning_ = false; return; }
        switch (choice) {
            case 1: handleCreateListing(); break;
            case 2: handleUpdateOrCancelListing(); break;
            case 3: handleMonitorSellerListings(); break;
            case 4: handleManualCloseAuction(); break;
            case 5: handleSellerTransactionsAndTrust(); break;
            case 6: handleViewNotifications(); break;
            case 0: currentUser_ = nullptr; statusMsg_ = "Logged out."; break;
            default: cout << "Invalid choice.\n"; break;
        }
    }

    void handleCreateListing() {
        cout << "\n--- Create New Auction Listing ---\n";
        cout << categoryTree_.formatCategoryTree();
        int catId = readIntInput("Select Category ID: ");
        const CategoryNode* catNode = categoryTree_.findCategoryById(catId);
        if (!catNode || catId <= 0) { cout << "Invalid category ID.\n"; return; }

        string title = readLineInput("Item Title: ");
        string desc = readLineInput("Item Description: ");
        double basePrice = readDoubleInput("Starting Base Price (PKR): ");
        int hours = readIntInput("Auction Duration (hours): ");
        bool isFeatured = (readIntInput("Feature in Live Ticker? (1=Yes, 0=No): ") == 1);

        string err;
        int newId = itemCatalog_.createListing(title, desc, catId, catNode->data.name,
                                               currentUser_->userId, currentUser_->username,
                                               basePrice, (long long)hours * 3600, isFeatured, &err);
        if (newId < 0) { cout << "Could not create listing: " << err << "\n"; return; }
        if (isFeatured) notificationQueue_.upsertFeaturedItem(newId, title, basePrice);
        saveAll();
        cout << "Listing created! Item ID is #" << newId << " under '" << categoryTree_.getCategoryPath(catId) << "'.\n";
    }

    void handleUpdateOrCancelListing() {
        handleMonitorSellerListings();
        cout << "  1. Update Listing Details\n  2. Cancel Listing\n";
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

    void handleMonitorSellerListings() {
        cout << "\n--- My Auction Listings ---\n";
        AuctionItem* mine = nullptr;
        int count = itemCatalog_.getItemsBySeller(currentUser_->userId, mine);
        printItemTable(mine, count);
        for (int i = 0; i < count; i++) {
            if (mine[i].bidCount > 0) {
                cout << "  Item #" << mine[i].itemId << " Leading Bidder: @"
                     << mine[i].leadingBidderUsername << " with PKR " << formatMoney(mine[i].currentHighestBid) << "\n";
            }
        }
        delete[] mine;
    }

    void handleManualCloseAuction() {
        handleMonitorSellerListings();
        int itemId = readIntInput("Enter Active Item ID to finalize/close now (0 to cancel): ");
        if (itemId <= 0) return;
        AuctionItem* item = itemCatalog_.findById(itemId);
        if (!item || item->sellerId != currentUser_->userId) {
            cout << "You can only close your own listings.\n";
            return;
        }
        string summary;
        if (finalizeAuctionById(itemId, &summary)) cout << summary << "\n";
        else cout << "Close failed: " << summary << "\n";
    }

    void handleSellerTransactionsAndTrust() {
        cout << "\n--- Completed Sales & Seller Trust Score ---\n";
        int partnerCount = 0;
        double score = computeSellerTrustScore(currentUser_->userId, &partnerCount);

        cout << "Computed Trust Score : " << formatMoney(score) << " / 100.00\n";
        cout << "Trading Partners     : " << partnerCount << " buyer(s)\n";
        int found = 0;
        for (int i = 0; i < txCount_; i++) {
            if (transactions_[i].sellerId == currentUser_->userId) {
                const Transaction& tx = transactions_[i];
                cout << "  Tx #" << tx.transactionId << " | Item #" << tx.itemId << " (" << tx.itemTitle
                     << ") | Buyer: @" << tx.buyerUsername << " | Price: PKR " << formatMoney(tx.finalPrice)
                     << " | " << (tx.isDisputed ? ("DISPUTED: " + tx.disputeNote) : "COMPLETED") << "\n";
                found++;
            }
        }
        if (found == 0) cout << "  (No completed sales yet.)\n";
    }

    void showAdminDashboard() {
        cout << "\n============================================================\n";
        cout << "  ADMIN DASHBOARD — " << currentUser_->fullName << " (@" << currentUser_->username << ")\n";
        cout << "============================================================\n";
        cout << "  1. Manage Users (View / Verify / Suspend / Activate / Delete)\n";
        cout << "  2. Moderate Auction Listings (Flag / Approve / Remove)\n";
        cout << "  3. Manage Category Hierarchy Tree (Add / Remove Subtree)\n";
        cout << "  4. Inspect Bid & System Audit Trail (Linked-List Stack LIFO)\n";
        cout << "  5. Review & Resolve Transaction Disputes\n";
        cout << "  6. Generate System-Wide Summary Report\n  0. Logout\n";

        int choice = readIntInput("Select option: ");
        if (!cin.good()) { isRunning_ = false; return; }
        switch (choice) {
            case 1: handleAdminManageUsers(); break;
            case 2: handleAdminModerateListings(); break;
            case 3: handleAdminCategoryManagement(); break;
            case 4: handleAdminAuditLogs(); break;
            case 5: handleAdminResolveDisputes(); break;
            case 6: handleAdminSystemReports(); break;
            case 0: currentUser_ = nullptr; statusMsg_ = "Logged out."; break;
            default: cout << "Invalid choice.\n"; break;
        }
    }

    void handleAdminManageUsers() {
        User* users = nullptr;
        int count = userManager_.exportAllUsers(users);
        cout << "\n--- Registered Users (" << count << ") ---\n";
        cout << left << setw(5) << "ID" << setw(16) << "Username" << setw(20) << "Full Name"
             << setw(9) << "Role" << setw(11) << "Status" << setw(10) << "Verified" << "Trust\n";
        cout << "----------------------------------------------------------------------------\n";
        for (int i = 0; i < count; i++) {
            cout << left << setw(5) << users[i].userId << setw(16) << users[i].username
                 << setw(20) << users[i].fullName << setw(9) << roleToString(users[i].role)
                 << setw(11) << userStatusToString(users[i].status)
                 << setw(10) << (users[i].isVerified ? "YES" : "NO") << formatMoney(users[i].trustScore) << "\n";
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

        if (ok) { saveAll(); cout << "User action completed successfully.\n"; }
        else cout << "Action failed" << (err.empty() ? "." : (": " + err)) << "\n";
    }

    void handleAdminModerateListings() {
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

    void handleAdminCategoryManagement() {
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
            if (id > 0) { saveAll(); cout << "Created Category #" << id << " (" << categoryTree_.getCategoryPath(id) << ").\n"; }
            else cout << "Failed: " << err << "\n";
        } else if (action == 2) {
            int catId = readIntInput("Category ID to delete (including subcategories): ");
            if (categoryTree_.removeCategorySubtree(catId, &err)) { saveAll(); cout << "Category subtree #" << catId << " removed.\n"; }
            else cout << "Failed: " << err << "\n";
        }
    }

    void handleAdminAuditLogs() {
        cout << "\n--- Bid & System Audit Trail (Linked-List Stack — Most Recent First) ---\n";
        AuditLogEntry* logs = nullptr;
        int count = bidHistory_.exportAllAuditLogs(logs);
        if (count == 0) { cout << "  (Audit trail is empty.)\n"; return; }

        int limit = (count < 25) ? count : 25;
        for (int i = 0; i < limit; i++) {
            const AuditLogEntry& e = logs[i];
            cout << "  [Log #" << e.logId << "] " << formatTimestamp(e.timestamp) << " | " << e.action
                 << " | @" << e.username << " | Item #" << e.itemId << " | PKR " << formatMoney(e.amount)
                 << " | " << e.details << "\n";
        }
        delete[] logs;
    }

    void applyDisputeUpdate(Transaction* tx, bool openDispute, const string& note) {
        tx->isDisputed = openDispute;
        tx->disputeNote = openDispute ? note : ("Resolved: " + note);

        double score = computeSellerTrustScore(tx->sellerId);
        userManager_.updateTrustScore(tx->sellerId, score);
        bidHistory_.recordAdminAuditEvent(
            currentUser_->userId, currentUser_->username, tx->itemId, -1,
            openDispute ? "DISPUTE_OPENED" : "DISPUTE_RESOLVED",
            tx->finalPrice, "Tx #" + to_string(tx->transactionId) + ": " + note);
        saveAll();
        cout << (openDispute ? "Dispute opened" : "Dispute resolved")
             << ". Seller trust score updated to " << formatMoney(score) << ".\n";
    }

    void handleAdminResolveDisputes() {
        cout << "\n--- Transactions & Dispute Resolution ---\n";
        if (txCount_ == 0) { cout << "  (No completed transactions yet.)\n"; return; }
        for (int i = 0; i < txCount_; i++) {
            const Transaction& t = transactions_[i];
            cout << "  Tx #" << t.transactionId << " | Item #" << t.itemId << " (" << t.itemTitle << ")"
                 << " | Seller: @" << t.sellerUsername << " -> Buyer: @" << t.buyerUsername
                 << " | PKR " << formatMoney(t.finalPrice) << " | "
                 << (t.isDisputed ? ("DISPUTED (" + t.disputeNote + ")") : "OK") << "\n";
        }

        cout << "Actions: 1=Flag Transaction as Disputed, 2=Resolve Dispute, 0=Back\n";
        int action = readIntInput("Action: ");
        if (action != 1 && action != 2) return;

        Transaction* tx = findTransactionById(readIntInput("Transaction ID: "));
        if (!tx) { cout << "Transaction not found.\n"; return; }

        if (action == 1 && !tx->isDisputed) {
            applyDisputeUpdate(tx, true, readLineInput("Dispute reason: "));
        } else if (action == 2 && tx->isDisputed) {
            applyDisputeUpdate(tx, false, readLineInput("Resolution note: "));
        } else {
            cout << "Transaction state already matches that action.\n";
        }
    }

    void handleAdminSystemReports() {
        User* users = nullptr;
        int userCount = userManager_.exportAllUsers(users);
        int bidders = 0, sellers = 0, admins = 0, suspended = 0;
        for (int i = 0; i < userCount; i++) {
            if (users[i].role == UserRole::BIDDER) bidders++;
            else if (users[i].role == UserRole::SELLER) sellers++;
            else admins++;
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
            else cancelledItems++;
        }
        if (itemCount > 1) itemCatalog_.mergeSort(items, itemCount, ItemSortField::CURRENT_HIGHEST_BID, false);

        double totalVolume = 0.0;
        int disputedTx = 0;
        for (int i = 0; i < txCount_; i++) {
            totalVolume += transactions_[i].finalPrice;
            if (transactions_[i].isDisputed) disputedTx++;
        }

        cout << "\n============================================================\n";
        cout << "         ONLINE AUCTION SYSTEM — ADMIN SUMMARY REPORT       \n";
        cout << "============================================================\n";
        cout << "Generated At      : " << formatTimestamp(getCurrentTimestamp()) << "\n";
        cout << "------------------------------------------------------------\n";
        cout << "USERS             : " << userCount << " (Bidders: " << bidders << ", Sellers: " << sellers
             << ", Admins: " << admins << ", Suspended: " << suspended << ")\n";
        cout << "CATEGORIES        : " << categoryTree_.getCategoryCount()
             << " (Tree Height: " << categoryTree_.getTreeHeight() << ")\n";
        cout << "AUCTION LISTINGS  : " << itemCount << " (Active: " << activeItems << ", Closed: " << closedItems
             << ", Flagged: " << flaggedItems << ", Cancelled: " << cancelledItems << ")\n";
        cout << "BIDS RECORDED     : " << bidHistory_.getTotalBidCount()
             << " (Audit Entries: " << bidHistory_.getAuditLogCount() << ")\n";
        cout << "TRANSACTIONS      : " << txCount_ << " | Total Volume: PKR " << formatMoney(totalVolume)
             << " | Disputed: " << disputedTx << "\n";
        cout << "------------------------------------------------------------\n";
        cout << "TOP ITEMS BY CURRENT HIGHEST BID (Merge Sort O(n log n)):\n";

        int topLimit = (itemCount < 5) ? itemCount : 5;
        if (topLimit == 0) cout << "  (No listings available.)\n";
        for (int i = 0; i < topLimit; i++) {
            cout << "  " << (i + 1) << ". [#" << items[i].itemId << "] " << items[i].title
                 << " | Top Bid: PKR " << formatMoney(items[i].currentHighestBid)
                 << " | Bids: " << items[i].bidCount
                 << " | Status: " << auctionStatusToString(items[i].status) << "\n";
        }
        cout << "============================================================\n";
        delete[] items;
    }
};

int main() {
    AuctionApp app("data");
    app.initialize();
    app.run();
    return 0;
}
