#ifndef AUCTION_APP_H
#define AUCTION_APP_H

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

// Coordinates all auction subsystems, user menus, and transactions.
class AuctionApp {
private:
    UserManager userManager_;
    CategoryTree categoryTree_;
    ItemCatalog itemCatalog_;
    BiddingEngine biddingEngine_;
    BidHistory bidHistory_;
    NotificationQueue notificationQueue_;
    TrustGraph trustGraph_;
    FileStorage storage_;

    Transaction* transactions_;
    int txCount_;
    int txCapacity_;
    int nextTransactionId_;

    User* currentUser_;
    bool isRunning_;

    void resizeTransactions(int newCapacity);
    void appendTransaction(const Transaction& tx);
    Transaction* findTransactionById(int transactionId);

    void syncFeaturedTickerFromCatalog();
    void recordCoBidsForNewBid(int bidderId, int newItemId);

    void showWelcomeMenu();
    void handleLogin();
    void handleRegistration();
    void handlePasswordRecovery();

    void showBidderDashboard();
    void handleBrowseCategories();
    void handleSearchFilterSortItems();
    void handlePlaceBid();
    void handleViewBidHistory();
    void handleRetractRecentBid();
    void handleBidderWatchlist();
    void handleBidderRecommendations();
    void handleViewNotifications();

    void showSellerDashboard();
    void handleCreateListing();
    void handleUpdateOrCancelListing();
    void handleMonitorSellerListings();
    void handleManualCloseAuction();
    void handleSellerTransactionsAndTrust();

    void showAdminDashboard();
    void handleAdminManageUsers();
    void handleAdminModerateListings();
    void handleAdminCategoryManagement();
    void handleAdminAuditLogs();
    void handleAdminResolveDisputes();
    void handleAdminSystemReports();

    int readIntInput(const std::string& prompt) const;
    double readDoubleInput(const std::string& prompt) const;
    std::string readLineInput(const std::string& prompt) const;

public:
    explicit AuctionApp(const std::string& dataDir = "data");
    ~AuctionApp();

    AuctionApp(const AuctionApp&) = delete;
    AuctionApp& operator=(const AuctionApp&) = delete;

    // Loads saved data or creates starter data on first run.
    bool initialize();

    void run();
    bool saveAll() const;

    // Closes expired auctions, picks winners, and queues alerts.
    int processExpiredAuctions();

    bool finalizeAuctionById(int itemId, std::string* outSummary = nullptr);
    std::string generateSystemReport() const;
};

#endif
