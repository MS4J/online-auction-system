#ifndef AUCTION_APP_H
#define AUCTION_APP_H

// ============================================================================
// File: include/AuctionApp.h
// Project: Online Auction Management System (CS-222 DSA Semester Project)
// Role: Top-Level Application Controller, Console UI & Reporting Engine
//
// Coordinates all core system subsystems:
//   - UserManager, CategoryTree, ItemCatalog, BiddingEngine, BidHistory,
//     NotificationQueue, TrustGraph, and FileStorage.
//
// Zero STL Containers: Uses custom dynamic array for completed Transactions.
// ============================================================================

#include "BidHistory.h"
#include "BiddingEngine.h"
#include "CategoryTree.h"
#include "FileStorage.h"
#include "ItemCatalog.h"
#include "Models.h"
#include "NotificationQueue.h"
#include "TrustGraph.h"
#include "UserManager.h"
#include <string>

class AuctionApp {
private:
    // --- Core System Modules ---
    UserManager userManager_;
    CategoryTree categoryTree_;
    ItemCatalog itemCatalog_;
    BiddingEngine biddingEngine_;
    BidHistory bidHistory_;
    NotificationQueue notificationQueue_;
    TrustGraph trustGraph_;
    FileStorage storage_;

    // --- Completed Transactions (Custom Dynamic Array) ---
    Transaction* transactions_;
    int txCount_;
    int txCapacity_;
    int nextTransactionId_;

    // --- Active Session State ---
    User* currentUser_;
    bool isRunning_;

    // --- Internal Transaction Array Helpers ---
    void resizeTransactions(int newCapacity);
    void appendTransaction(const Transaction& tx);
    Transaction* findTransactionById(int transactionId);

    // --- Co-Bidding & Ticker Sync Helpers ---
    void syncFeaturedTickerFromCatalog();
    void recordCoBidsForNewBid(int bidderId, int newItemId);

    // --- Role-Based Console Menus (Requirements Section 2) ---
    void showWelcomeMenu();
    void handleLogin();
    void handleRegistration();
    void handlePasswordRecovery();

    // 1. Bidder (Buyer) Dashboard — Req 1.1 to 1.7
    void showBidderDashboard();
    void handleBrowseCategories();
    void handleSearchFilterSortItems();
    void handlePlaceBid();
    void handleViewBidHistory();
    void handleRetractRecentBid();
    void handleBidderWatchlist();
    void handleBidderRecommendations();
    void handleViewNotifications();

    // 2. Seller (Auctioneer) Dashboard — Req 2.1 to 2.4
    void showSellerDashboard();
    void handleCreateListing();
    void handleUpdateOrCancelListing();
    void handleMonitorSellerListings();
    void handleManualCloseAuction();
    void handleSellerTransactionsAndTrust();

    // 3. Admin (System Manager) Dashboard — Req 3.1 to 3.4
    void showAdminDashboard();
    void handleAdminManageUsers();
    void handleAdminModerateListings();
    void handleAdminCategoryManagement();
    void handleAdminAuditLogs();
    void handleAdminResolveDisputes();
    void handleAdminSystemReports();

    // --- Console Input Helpers ---
    int readIntInput(const std::string& prompt) const;
    double readDoubleInput(const std::string& prompt) const;
    std::string readLineInput(const std::string& prompt) const;

public:
    explicit AuctionApp(const std::string& dataDir = "data");
    ~AuctionApp();

    // Prevent accidental copying of the entire application state
    AuctionApp(const AuctionApp&) = delete;
    AuctionApp& operator=(const AuctionApp&) = delete;

    // Loads persistent data from data/*.txt (or seeds defaults on first run),
    // rebuilds Max-Heaps, TrustGraph, and Featured Circular Ticker.
    // Time Complexity: O(N log N)
    bool initialize();

    // Main interactive console loop (Welcome -> Role Dashboard -> Exit).
    void run();

    // Saves all users, categories, items, bids, transactions, notifications,
    // and audit logs back to data/*.txt. Time Complexity: O(N)
    bool saveAll() const;

    // Scans for expired ACTIVE auctions, enqueues them into ClosingArrayQueue,
    // dequeues each in FIFO order, determines winners via Max-Heap, creates
    // Transactions, updates TrustGraph, and dispatches Notifications.
    // Returns number of auctions closed. Time Complexity: O(N + K log M)
    int processExpiredAuctions();

    // Closes a single auction (either expired or manually finalized by Seller),
    // determining winner, updating TrustGraph, and queueing alerts.
    // Time Complexity: O(log M + V + E)
    bool finalizeAuctionById(int itemId, std::string* outSummary = nullptr);

    // Generates formatted Admin summary report (total volume, top-bid items,
    // active users, dispute count) using sorting & traversal (Breakdown 8.2).
    // Time Complexity: O(N log N)
    std::string generateSystemReport() const;
};

#endif // AUCTION_APP_H
