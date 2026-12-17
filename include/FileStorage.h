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

// Pipe-delimited ('|') file persistence for all system data.
class FileStorage {
private:
    std::string dataDir_;

    std::string buildFilePath(const std::string& filename) const;
    int splitPipeLine(const std::string& line, std::string* outFields, int maxFields) const;

public:
    FileStorage(const std::string& dataDirectory = "data")
        : dataDir_(dataDirectory.empty() ? "data" : dataDirectory) {}

    bool saveUsers(const UserManager& userManager) const;
    bool loadUsers(UserManager& userManager) const;

    bool saveCategories(const CategoryTree& categoryTree) const;
    bool loadCategories(CategoryTree& categoryTree) const;

    bool saveItems(const ItemCatalog& itemCatalog) const;
    bool loadItems(ItemCatalog& itemCatalog) const;

    bool saveBidState(const BidHistory& bidHistory) const;
    bool loadBidState(BidHistory& bidHistory, BiddingEngine& biddingEngine) const;

    bool saveNotificationState(const NotificationQueue& notificationQueue) const;
    bool loadNotificationState(NotificationQueue& notificationQueue) const;

    bool saveTransactions(const Transaction* transactions, int count) const;
    int loadTransactions(Transaction*& outTransactions) const;

    void initializeOrSeedCoreData(UserManager& userManager,
                                  CategoryTree& categoryTree,
                                  ItemCatalog& itemCatalog) const;
};

#endif
