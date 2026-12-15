#ifndef FILE_STORAGE_H
#define FILE_STORAGE_H

// ============================================================================
// File: include/FileStorage.h
// Project: Online Auction Management System (CS-222 DSA Semester Project)
// Feature: Feature 8 — Persistent File Storage & System Reporting
// DSA Concepts:
//   1. File Handling (<fstream>) using safe pipe-delimited ('|') text records
//      stored in the data/ directory:
//        - data/users.txt
//        - data/categories.txt
//        - data/items.txt
//        - data/bids.txt
//        - data/transactions.txt
//        - data/notifications.txt
//        - data/audit_logs.txt
//   2. Dynamic Arrays for returning loaded records cleanly across subsystems
// ============================================================================

#include "BidHistory.h"
#include "BiddingEngine.h"
#include "CategoryTree.h"
#include "ItemCatalog.h"
#include "Models.h"
#include "NotificationQueue.h"
#include "UserManager.h"
#include <string>

class FileStorage {
private:
    std::string dataDir_; // Base directory path (default: "data")

    // Joins dataDir_ with filename cleanly (e.g. "data/users.txt"). Time: O(L)
    std::string buildFilePath(const std::string& filename) const;

    // Splits a pipe-delimited ('|') record line into outFields[0..maxFields-1].
    // Returns number of parsed tokens. Time Complexity: O(L)
    int splitPipeLine(const std::string& line,
                      std::string* outFields,
                      int maxFields) const;

public:
    explicit FileStorage(const std::string& dataDirectory = "data");

    const std::string& getDataDirectory() const;
    void setDataDirectory(const std::string& dataDirectory);

    // --- Subsystem Persistence ---

    // Serializes/deserializes UserManager <-> data/users.txt. Time: O(N)
    bool saveUsers(const UserManager& userManager,
                   std::string* outError = nullptr) const;
    bool loadUsers(UserManager& userManager,
                   std::string* outError = nullptr) const;

    // Serializes/deserializes CategoryTree <-> data/categories.txt. Time: O(N)
    bool saveCategories(const CategoryTree& categoryTree,
                        std::string* outError = nullptr) const;
    bool loadCategories(CategoryTree& categoryTree,
                        std::string* outError = nullptr) const;

    // Serializes/deserializes ItemCatalog <-> data/items.txt. Time: O(N)
    bool saveItems(const ItemCatalog& itemCatalog,
                   std::string* outError = nullptr) const;
    bool loadItems(ItemCatalog& itemCatalog,
                   std::string* outError = nullptr) const;

    // Persists BidHistory (bids + audit logs) and reloads into both BidHistory
    // and BiddingEngine Max-Heaps. Time Complexity: O(N log N) on load, O(N) save
    bool saveBidState(const BidHistory& bidHistory,
                      std::string* outError = nullptr) const;
    bool loadBidState(BidHistory& bidHistory,
                      BiddingEngine& biddingEngine,
                      std::string* outError = nullptr) const;

    // Persists and reloads NotificationQueue inbox history. Time: O(N)
    bool saveNotificationState(const NotificationQueue& notificationQueue,
                               std::string* outError = nullptr) const;
    bool loadNotificationState(NotificationQueue& notificationQueue,
                               std::string* outError = nullptr) const;

    // --- Raw Record Array Persistence ---

    // Saves/loads Bid records <-> data/bids.txt.
    // loadBids allocates `outBids` (caller must `delete[] outBids`) and returns count.
    // Time Complexity: O(N)
    bool saveBids(const Bid* bids,
                  int count,
                  std::string* outError = nullptr) const;
    int loadBids(Bid*& outBids,
                 std::string* outError = nullptr) const;

    // Saves/loads Transaction records <-> data/transactions.txt.
    // loadTransactions allocates `outTransactions` (caller `delete[]`s). Time: O(N)
    bool saveTransactions(const Transaction* transactions,
                          int count,
                          std::string* outError = nullptr) const;
    int loadTransactions(Transaction*& outTransactions,
                         std::string* outError = nullptr) const;

    // Saves/loads Notification records <-> data/notifications.txt.
    // loadNotifications allocates `outNotifications` (caller `delete[]`s). Time: O(N)
    bool saveNotifications(const Notification* notifications,
                           int count,
                           std::string* outError = nullptr) const;
    int loadNotifications(Notification*& outNotifications,
                          std::string* outError = nullptr) const;

    // Saves/loads AuditLogEntry records <-> data/audit_logs.txt.
    // loadAuditLogs allocates `outLogs` (caller `delete[]`s). Time: O(N)
    bool saveAuditLogs(const AuditLogEntry* logs,
                       int count,
                       std::string* outError = nullptr) const;
    int loadAuditLogs(AuditLogEntry*& outLogs,
                      std::string* outError = nullptr) const;

    // --- First-Run Bootstrap & Demo Data Seeding ---

    // Loads existing core files if present; if empty/missing, seeds default Admin,
    // sample Sellers/Bidders, default CategoryTree, and starter active items so
    // the app is immediately ready for testing and Viva demonstrations.
    // Time Complexity: O(N)
    void initializeOrSeedCoreData(UserManager& userManager,
                                  CategoryTree& categoryTree,
                                  ItemCatalog& itemCatalog) const;
};

#endif // FILE_STORAGE_H
