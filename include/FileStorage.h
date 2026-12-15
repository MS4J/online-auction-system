#ifndef FILE_STORAGE_H
#define FILE_STORAGE_H

#include "BidHistory.h"
#include "BiddingEngine.h"
#include "CategoryTree.h"
#include "ItemCatalog.h"
#include "Models.h"
#include "NotificationQueue.h"
#include "UserManager.h"
#include <string>

// Saves and loads all auction data as '|' separated text files.
class FileStorage {
private:
    std::string dataDir_;

    std::string buildFilePath(const std::string& filename) const;
    int splitPipeLine(const std::string& line,
                      std::string* outFields,
                      int maxFields) const;

public:
    explicit FileStorage(const std::string& dataDirectory = "data");

    const std::string& getDataDirectory() const;
    void setDataDirectory(const std::string& dataDirectory);

    bool saveUsers(const UserManager& userManager,
                   std::string* outError = nullptr) const;
    bool loadUsers(UserManager& userManager,
                   std::string* outError = nullptr) const;

    bool saveCategories(const CategoryTree& categoryTree,
                        std::string* outError = nullptr) const;
    bool loadCategories(CategoryTree& categoryTree,
                        std::string* outError = nullptr) const;

    bool saveItems(const ItemCatalog& itemCatalog,
                   std::string* outError = nullptr) const;
    bool loadItems(ItemCatalog& itemCatalog,
                   std::string* outError = nullptr) const;

    bool saveBidState(const BidHistory& bidHistory,
                      std::string* outError = nullptr) const;
    bool loadBidState(BidHistory& bidHistory,
                      BiddingEngine& biddingEngine,
                      std::string* outError = nullptr) const;

    bool saveNotificationState(const NotificationQueue& notificationQueue,
                               std::string* outError = nullptr) const;
    bool loadNotificationState(NotificationQueue& notificationQueue,
                               std::string* outError = nullptr) const;

    bool saveBids(const Bid* bids,
                  int count,
                  std::string* outError = nullptr) const;
    int loadBids(Bid*& outBids,
                 std::string* outError = nullptr) const;

    bool saveTransactions(const Transaction* transactions,
                          int count,
                          std::string* outError = nullptr) const;
    int loadTransactions(Transaction*& outTransactions,
                         std::string* outError = nullptr) const;

    bool saveNotifications(const Notification* notifications,
                           int count,
                           std::string* outError = nullptr) const;
    int loadNotifications(Notification*& outNotifications,
                          std::string* outError = nullptr) const;

    bool saveAuditLogs(const AuditLogEntry* logs,
                       int count,
                       std::string* outError = nullptr) const;
    int loadAuditLogs(AuditLogEntry*& outLogs,
                      std::string* outError = nullptr) const;

    // Loads saved files, or seeds default users, categories, and items if missing.
    void initializeOrSeedCoreData(UserManager& userManager,
                                  CategoryTree& categoryTree,
                                  ItemCatalog& itemCatalog) const;
};

#endif
