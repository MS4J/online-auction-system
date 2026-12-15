// ============================================================================
// File: src/FileStorage.cpp
// Project: Online Auction Management System (CS-222 DSA Semester Project)
// Feature: Feature 8 — Persistent File Storage & System Reporting
// DSA Concepts:
//   - File Handling (<fstream>) with pipe-delimited ('|') record serialization
//   - Custom Dynamic Array growth for deserialized Bid, Transaction,
//     Notification, and AuditLogEntry tables (zero STL containers)
// ============================================================================

#include "FileStorage.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

using namespace std;

// Ensures output directory exists before writing files
static void ensureDirectoryExists(const string& dirPath) {
    if (dirPath.empty()) {
        return;
    }
    error_code ec;
    filesystem::create_directories(dirPath, ec);
}

// Formats a double with 2 decimal places for clean monetary records
static string formatMoney(double value) {
    ostringstream oss;
    oss << fixed << setprecision(2) << value;
    return oss.str();
}

// Safe string -> int parser
static bool parseIntStrict(const string& s, int& outVal) {
    try {
        outVal = stoi(s);
        return true;
    } catch (...) {
        return false;
    }
}

// Safe string -> long long parser
static bool parseLongLongStrict(const string& s, long long& outVal) {
    try {
        outVal = stoll(s);
        return true;
    } catch (...) {
        return false;
    }
}

// Safe string -> double parser
static bool parseDoubleStrict(const string& s, double& outVal) {
    try {
        outVal = stod(s);
        return true;
    } catch (...) {
        return false;
    }
}

// Parses "1" / "true" as true, anything else as false
static bool parseBoolToken(const string& s) {
    return (s == "1" || s == "true" || s == "TRUE");
}

// Looks up a category ID by name, returning fallbackId if not found
static int findCategoryIdOrDefault(const CategoryTree& tree,
                                   const string& catName,
                                   int fallbackId) {
    const CategoryNode* node = tree.findCategoryByName(catName);
    if (node != nullptr) {
        return node->data.categoryId;
    }
    return fallbackId;
}

// Manual dynamic array append helper (zero STL <vector>)
template <typename T>
static void appendDynamicRecord(T*& buffer, int& count, int& capacity, const T& item) {
    if (count >= capacity) {
        int newCap = (capacity <= 0) ? 16 : (capacity * 2);
        T* nextBuf = new T[newCap];
        for (int i = 0; i < count; i++) {
            nextBuf[i] = buffer[i];
        }
        delete[] buffer;
        buffer = nextBuf;
        capacity = newCap;
    }
    buffer[count++] = item;
}

// ============================================================================
// Constructor & Path Helpers
// ============================================================================

FileStorage::FileStorage(const string& dataDirectory)
    : dataDir_(dataDirectory.empty() ? "data" : dataDirectory) {}

const string& FileStorage::getDataDirectory() const {
    return dataDir_;
}

void FileStorage::setDataDirectory(const string& dataDirectory) {
    dataDir_ = dataDirectory.empty() ? "data" : dataDirectory;
}

string FileStorage::buildFilePath(const string& filename) const {
    if (dataDir_.empty()) {
        return filename;
    }
    char lastChar = dataDir_[dataDir_.length() - 1];
    if (lastChar == '/' || lastChar == '\\') {
        return dataDir_ + filename;
    }
    return dataDir_ + "/" + filename;
}

int FileStorage::splitPipeLine(const string& line,
                               string* outFields,
                               int maxFields) const {
    if (outFields == nullptr || maxFields <= 0 || line.empty()) {
        return 0;
    }

    // Strip trailing '\r' so Windows CRLF and Unix LF parse identically
    string cleanLine = line;
    if (!cleanLine.empty() && cleanLine[cleanLine.length() - 1] == '\r') {
        cleanLine.erase(cleanLine.length() - 1);
    }
    if (cleanLine.empty()) {
        return 0;
    }

    int fieldCount = 0;
    size_t start = 0;
    while (fieldCount < maxFields) {
        size_t delimPos = cleanLine.find('|', start);
        if (delimPos == string::npos) {
            outFields[fieldCount++] = cleanLine.substr(start);
            break;
        }
        outFields[fieldCount++] = cleanLine.substr(start, delimPos - start);
        start = delimPos + 1;
        if (start == cleanLine.length() && fieldCount < maxFields) {
            // Preserve trailing empty field when line ends with '|'
            outFields[fieldCount++] = "";
            break;
        }
    }
    return fieldCount;
}

// ============================================================================
// 1. Users Persistence (data/users.txt)
// Schema (11 fields):
//   userId|username|password|fullName|email|securityQuestion|securityAnswer|
//   role|status|isVerified|trustScore
// ============================================================================

bool FileStorage::saveUsers(const UserManager& userManager,
                            string* outError) const {
    ensureDirectoryExists(dataDir_);
    string path = buildFilePath("users.txt");
    ofstream out(path.c_str(), ios::trunc);
    if (!out.is_open()) {
        if (outError != nullptr) {
            *outError = "Failed to open " + path + " for writing.";
        }
        return false;
    }

    out << "# userId|username|password|fullName|email|securityQuestion|securityAnswer|role|status|isVerified|trustScore\n";

    User* users = nullptr;
    int count = userManager.exportAllUsers(users);
    for (int i = 0; i < count; i++) {
        const User& u = users[i];
        out << u.userId << '|'
            << sanitizeField(u.username) << '|'
            << sanitizeField(u.password) << '|'
            << sanitizeField(u.fullName) << '|'
            << sanitizeField(u.email) << '|'
            << sanitizeField(u.securityQuestion) << '|'
            << sanitizeField(u.securityAnswer) << '|'
            << roleToString(u.role) << '|'
            << userStatusToString(u.status) << '|'
            << (u.isVerified ? 1 : 0) << '|'
            << formatMoney(u.trustScore) << '\n';
    }
    delete[] users;
    return true;
}

bool FileStorage::loadUsers(UserManager& userManager,
                            string* outError) const {
    string path = buildFilePath("users.txt");
    ifstream in(path.c_str());
    if (!in.is_open()) {
        if (outError != nullptr) {
            *outError = "Users file not found: " + path;
        }
        return false;
    }

    userManager.clear();
    string line;
    string fields[12];
    while (getline(in, line)) {
        if (line.empty() || line[0] == '#' || line[0] == '\r') {
            continue;
        }
        if (splitPipeLine(line, fields, 11) < 11) {
            continue;
        }

        int userId = -1;
        double trust = 100.0;
        if (!parseIntStrict(fields[0], userId) || !parseDoubleStrict(fields[10], trust)) {
            continue;
        }

        User user(userId,
                  fields[1],
                  fields[2],
                  fields[3],
                  fields[4],
                  fields[5],
                  fields[6],
                  stringToRole(fields[7]),
                  stringToUserStatus(fields[8]),
                  parseBoolToken(fields[9]),
                  trust);
        userManager.insertLoadedUser(user);
    }
    return true;
}

// ============================================================================
// 2. Categories Persistence (data/categories.txt)
// Schema (4 fields, saved in pre-order so parents appear before children):
//   categoryId|parentCategoryId|name|description
// ============================================================================

bool FileStorage::saveCategories(const CategoryTree& categoryTree,
                                 string* outError) const {
    ensureDirectoryExists(dataDir_);
    string path = buildFilePath("categories.txt");
    ofstream out(path.c_str(), ios::trunc);
    if (!out.is_open()) {
        if (outError != nullptr) {
            *outError = "Failed to open " + path + " for writing.";
        }
        return false;
    }

    out << "# categoryId|parentCategoryId|name|description\n";

    CategoryInfo* categories = nullptr;
    int count = categoryTree.exportAllCategories(categories);
    for (int i = 0; i < count; i++) {
        const CategoryInfo& c = categories[i];
        out << c.categoryId << '|'
            << c.parentCategoryId << '|'
            << sanitizeField(c.name) << '|'
            << sanitizeField(c.description) << '\n';
    }
    delete[] categories;
    return true;
}

bool FileStorage::loadCategories(CategoryTree& categoryTree,
                                 string* outError) const {
    string path = buildFilePath("categories.txt");
    ifstream in(path.c_str());
    if (!in.is_open()) {
        if (outError != nullptr) {
            *outError = "Categories file not found: " + path;
        }
        return false;
    }

    categoryTree.clear();
    string line;
    string fields[6];
    while (getline(in, line)) {
        if (line.empty() || line[0] == '#' || line[0] == '\r') {
            continue;
        }
        if (splitPipeLine(line, fields, 4) < 4) {
            continue;
        }

        int catId = -1;
        int parentId = 0;
        if (!parseIntStrict(fields[0], catId) || !parseIntStrict(fields[1], parentId)) {
            continue;
        }

        CategoryInfo info(catId, parentId, fields[2], fields[3]);
        categoryTree.insertLoadedCategory(info);
    }
    return true;
}

// ============================================================================
// 3. Auction Items Persistence (data/items.txt)
// Schema (16 fields):
//   itemId|title|description|categoryId|categoryName|sellerId|sellerUsername|
//   basePrice|currentHighestBid|leadingBidderId|leadingBidderUsername|
//   bidCount|createdAt|closingTime|status|isFeatured
// ============================================================================

bool FileStorage::saveItems(const ItemCatalog& itemCatalog,
                            string* outError) const {
    ensureDirectoryExists(dataDir_);
    string path = buildFilePath("items.txt");
    ofstream out(path.c_str(), ios::trunc);
    if (!out.is_open()) {
        if (outError != nullptr) {
            *outError = "Failed to open " + path + " for writing.";
        }
        return false;
    }

    out << "# itemId|title|description|categoryId|categoryName|sellerId|sellerUsername|basePrice|currentHighestBid|leadingBidderId|leadingBidderUsername|bidCount|createdAt|closingTime|status|isFeatured\n";

    AuctionItem* items = nullptr;
    int count = itemCatalog.exportAllItems(items);
    for (int i = 0; i < count; i++) {
        const AuctionItem& item = items[i];
        out << item.itemId << '|'
            << sanitizeField(item.title) << '|'
            << sanitizeField(item.description) << '|'
            << item.categoryId << '|'
            << sanitizeField(item.categoryName) << '|'
            << item.sellerId << '|'
            << sanitizeField(item.sellerUsername) << '|'
            << formatMoney(item.basePrice) << '|'
            << formatMoney(item.currentHighestBid) << '|'
            << item.leadingBidderId << '|'
            << sanitizeField(item.leadingBidderUsername) << '|'
            << item.bidCount << '|'
            << item.createdAt << '|'
            << item.closingTime << '|'
            << auctionStatusToString(item.status) << '|'
            << (item.isFeatured ? 1 : 0) << '\n';
    }
    delete[] items;
    return true;
}

bool FileStorage::loadItems(ItemCatalog& itemCatalog,
                            string* outError) const {
    string path = buildFilePath("items.txt");
    ifstream in(path.c_str());
    if (!in.is_open()) {
        if (outError != nullptr) {
            *outError = "Items file not found: " + path;
        }
        return false;
    }

    itemCatalog.clear();
    string line;
    string fields[18];
    while (getline(in, line)) {
        if (line.empty() || line[0] == '#' || line[0] == '\r') {
            continue;
        }
        if (splitPipeLine(line, fields, 16) < 16) {
            continue;
        }

        AuctionItem item;
        if (!parseIntStrict(fields[0], item.itemId) ||
            !parseIntStrict(fields[3], item.categoryId) ||
            !parseIntStrict(fields[5], item.sellerId) ||
            !parseDoubleStrict(fields[7], item.basePrice) ||
            !parseDoubleStrict(fields[8], item.currentHighestBid) ||
            !parseIntStrict(fields[9], item.leadingBidderId) ||
            !parseIntStrict(fields[11], item.bidCount) ||
            !parseLongLongStrict(fields[12], item.createdAt) ||
            !parseLongLongStrict(fields[13], item.closingTime)) {
            continue;
        }

        item.title = fields[1];
        item.description = fields[2];
        item.categoryName = fields[4];
        item.sellerUsername = fields[6];
        item.leadingBidderUsername = fields[10].empty() ? "None" : fields[10];
        item.status = stringToAuctionStatus(fields[14]);
        item.isFeatured = parseBoolToken(fields[15]);

        itemCatalog.insertLoadedItem(item);
    }
    return true;
}

// ============================================================================
// 4. Unified Subsystem Convenience Wrappers (BidHistory, BiddingEngine, Notifications)
// ============================================================================

bool FileStorage::saveBidState(const BidHistory& bidHistory,
                               string* outError) const {
    Bid* bids = nullptr;
    int bidCount = bidHistory.exportAllBids(bids);
    bool bidsOk = saveBids(bids, bidCount, outError);
    delete[] bids;

    AuditLogEntry* logs = nullptr;
    int logCount = bidHistory.exportAllAuditLogs(logs);
    bool logsOk = saveAuditLogs(logs, logCount, outError);
    delete[] logs;

    return bidsOk && logsOk;
}

bool FileStorage::loadBidState(BidHistory& bidHistory,
                               BiddingEngine& biddingEngine,
                               string* outError) const {
    bidHistory.clear();
    biddingEngine.clear();

    Bid* bids = nullptr;
    int bidCount = loadBids(bids, outError);
    for (int i = 0; i < bidCount; i++) {
        bidHistory.loadSavedBid(bids[i]);
        biddingEngine.loadHistoricalBid(bids[i]);
    }
    delete[] bids;

    // Reload audit logs bottom-to-top so LinkedListStack keeps exact LIFO order
    AuditLogEntry* logs = nullptr;
    int logCount = loadAuditLogs(logs, nullptr);
    for (int i = logCount - 1; i >= 0; i--) {
        bidHistory.loadSavedAuditLog(logs[i]);
    }
    delete[] logs;

    return (bidCount >= 0);
}

bool FileStorage::saveNotificationState(const NotificationQueue& notificationQueue,
                                        string* outError) const {
    Notification* notifications = nullptr;
    int count = notificationQueue.exportAllNotifications(notifications);
    bool ok = saveNotifications(notifications, count, outError);
    delete[] notifications;
    return ok;
}

bool FileStorage::loadNotificationState(NotificationQueue& notificationQueue,
                                        string* outError) const {
    Notification* notifications = nullptr;
    int count = loadNotifications(notifications, outError);
    for (int i = 0; i < count; i++) {
        notificationQueue.loadSavedNotification(notifications[i]);
    }
    delete[] notifications;
    return (count >= 0);
}

// ============================================================================
// 5. Raw Record Array Persistence (bids, transactions, notifications, audit_logs)
// ============================================================================

bool FileStorage::saveBids(const Bid* bids,
                           int count,
                           string* outError) const {
    ensureDirectoryExists(dataDir_);
    string path = buildFilePath("bids.txt");
    ofstream out(path.c_str(), ios::trunc);
    if (!out.is_open()) {
        if (outError != nullptr) {
            *outError = "Failed to open " + path + " for writing.";
        }
        return false;
    }

    out << "# bidId|itemId|bidderId|bidderUsername|amount|timestamp|isRetracted\n";
    if (bids != nullptr) {
        for (int i = 0; i < count; i++) {
            const Bid& b = bids[i];
            out << b.bidId << '|'
                << b.itemId << '|'
                << b.bidderId << '|'
                << sanitizeField(b.bidderUsername) << '|'
                << formatMoney(b.amount) << '|'
                << b.timestamp << '|'
                << (b.isRetracted ? 1 : 0) << '\n';
        }
    }
    return true;
}

int FileStorage::loadBids(Bid*& outBids, string* outError) const {
    outBids = nullptr;
    string path = buildFilePath("bids.txt");
    ifstream in(path.c_str());
    if (!in.is_open()) {
        if (outError != nullptr) {
            *outError = "Bids file not found: " + path;
        }
        return 0;
    }

    int count = 0;
    int capacity = 0;
    string line;
    string fields[8];
    while (getline(in, line)) {
        if (line.empty() || line[0] == '#' || line[0] == '\r') {
            continue;
        }
        if (splitPipeLine(line, fields, 7) < 7) {
            continue;
        }

        Bid b;
        if (!parseIntStrict(fields[0], b.bidId) ||
            !parseIntStrict(fields[1], b.itemId) ||
            !parseIntStrict(fields[2], b.bidderId) ||
            !parseDoubleStrict(fields[4], b.amount) ||
            !parseLongLongStrict(fields[5], b.timestamp)) {
            continue;
        }
        b.bidderUsername = fields[3];
        b.isRetracted = parseBoolToken(fields[6]);
        appendDynamicRecord(outBids, count, capacity, b);
    }
    return count;
}

bool FileStorage::saveTransactions(const Transaction* transactions,
                                   int count,
                                   string* outError) const {
    ensureDirectoryExists(dataDir_);
    string path = buildFilePath("transactions.txt");
    ofstream out(path.c_str(), ios::trunc);
    if (!out.is_open()) {
        if (outError != nullptr) {
            *outError = "Failed to open " + path + " for writing.";
        }
        return false;
    }

    out << "# transactionId|itemId|itemTitle|sellerId|sellerUsername|buyerId|buyerUsername|finalPrice|timestamp|isDisputed|disputeNote\n";
    if (transactions != nullptr) {
        for (int i = 0; i < count; i++) {
            const Transaction& t = transactions[i];
            out << t.transactionId << '|'
                << t.itemId << '|'
                << sanitizeField(t.itemTitle) << '|'
                << t.sellerId << '|'
                << sanitizeField(t.sellerUsername) << '|'
                << t.buyerId << '|'
                << sanitizeField(t.buyerUsername) << '|'
                << formatMoney(t.finalPrice) << '|'
                << t.timestamp << '|'
                << (t.isDisputed ? 1 : 0) << '|'
                << sanitizeField(t.disputeNote) << '\n';
        }
    }
    return true;
}

int FileStorage::loadTransactions(Transaction*& outTransactions,
                                  string* outError) const {
    outTransactions = nullptr;
    string path = buildFilePath("transactions.txt");
    ifstream in(path.c_str());
    if (!in.is_open()) {
        if (outError != nullptr) {
            *outError = "Transactions file not found: " + path;
        }
        return 0;
    }

    int count = 0;
    int capacity = 0;
    string line;
    string fields[12];
    while (getline(in, line)) {
        if (line.empty() || line[0] == '#' || line[0] == '\r') {
            continue;
        }
        if (splitPipeLine(line, fields, 11) < 11) {
            continue;
        }

        Transaction t;
        if (!parseIntStrict(fields[0], t.transactionId) ||
            !parseIntStrict(fields[1], t.itemId) ||
            !parseIntStrict(fields[3], t.sellerId) ||
            !parseIntStrict(fields[5], t.buyerId) ||
            !parseDoubleStrict(fields[7], t.finalPrice) ||
            !parseLongLongStrict(fields[8], t.timestamp)) {
            continue;
        }
        t.itemTitle = fields[2];
        t.sellerUsername = fields[4];
        t.buyerUsername = fields[6];
        t.isDisputed = parseBoolToken(fields[9]);
        t.disputeNote = fields[10];
        appendDynamicRecord(outTransactions, count, capacity, t);
    }
    return count;
}

bool FileStorage::saveNotifications(const Notification* notifications,
                                    int count,
                                    string* outError) const {
    ensureDirectoryExists(dataDir_);
    string path = buildFilePath("notifications.txt");
    ofstream out(path.c_str(), ios::trunc);
    if (!out.is_open()) {
        if (outError != nullptr) {
            *outError = "Failed to open " + path + " for writing.";
        }
        return false;
    }

    out << "# notificationId|recipientUserId|relatedItemId|type|message|timestamp|isRead\n";
    if (notifications != nullptr) {
        for (int i = 0; i < count; i++) {
            const Notification& n = notifications[i];
            out << n.notificationId << '|'
                << n.recipientUserId << '|'
                << n.relatedItemId << '|'
                << notificationTypeToString(n.type) << '|'
                << sanitizeField(n.message) << '|'
                << n.timestamp << '|'
                << (n.isRead ? 1 : 0) << '\n';
        }
    }
    return true;
}

int FileStorage::loadNotifications(Notification*& outNotifications,
                                   string* outError) const {
    outNotifications = nullptr;
    string path = buildFilePath("notifications.txt");
    ifstream in(path.c_str());
    if (!in.is_open()) {
        if (outError != nullptr) {
            *outError = "Notifications file not found: " + path;
        }
        return 0;
    }

    int count = 0;
    int capacity = 0;
    string line;
    string fields[8];
    while (getline(in, line)) {
        if (line.empty() || line[0] == '#' || line[0] == '\r') {
            continue;
        }
        if (splitPipeLine(line, fields, 7) < 7) {
            continue;
        }

        Notification n;
        if (!parseIntStrict(fields[0], n.notificationId) ||
            !parseIntStrict(fields[1], n.recipientUserId) ||
            !parseIntStrict(fields[2], n.relatedItemId) ||
            !parseLongLongStrict(fields[5], n.timestamp)) {
            continue;
        }
        n.type = stringToNotificationType(fields[3]);
        n.message = fields[4];
        n.isRead = parseBoolToken(fields[6]);
        appendDynamicRecord(outNotifications, count, capacity, n);
    }
    return count;
}

bool FileStorage::saveAuditLogs(const AuditLogEntry* logs,
                                int count,
                                string* outError) const {
    ensureDirectoryExists(dataDir_);
    string path = buildFilePath("audit_logs.txt");
    ofstream out(path.c_str(), ios::trunc);
    if (!out.is_open()) {
        if (outError != nullptr) {
            *outError = "Failed to open " + path + " for writing.";
        }
        return false;
    }

    out << "# logId|bidId|itemId|userId|username|action|amount|timestamp|details\n";
    if (logs != nullptr) {
        for (int i = 0; i < count; i++) {
            const AuditLogEntry& e = logs[i];
            out << e.logId << '|'
                << e.bidId << '|'
                << e.itemId << '|'
                << e.userId << '|'
                << sanitizeField(e.username) << '|'
                << sanitizeField(e.action) << '|'
                << formatMoney(e.amount) << '|'
                << e.timestamp << '|'
                << sanitizeField(e.details) << '\n';
        }
    }
    return true;
}

int FileStorage::loadAuditLogs(AuditLogEntry*& outLogs,
                               string* outError) const {
    outLogs = nullptr;
    string path = buildFilePath("audit_logs.txt");
    ifstream in(path.c_str());
    if (!in.is_open()) {
        if (outError != nullptr) {
            *outError = "Audit logs file not found: " + path;
        }
        return 0;
    }

    int count = 0;
    int capacity = 0;
    string line;
    string fields[10];
    while (getline(in, line)) {
        if (line.empty() || line[0] == '#' || line[0] == '\r') {
            continue;
        }
        if (splitPipeLine(line, fields, 9) < 9) {
            continue;
        }

        AuditLogEntry e;
        if (!parseIntStrict(fields[0], e.logId) ||
            !parseIntStrict(fields[1], e.bidId) ||
            !parseIntStrict(fields[2], e.itemId) ||
            !parseIntStrict(fields[3], e.userId) ||
            !parseDoubleStrict(fields[6], e.amount) ||
            !parseLongLongStrict(fields[7], e.timestamp)) {
            continue;
        }
        e.username = fields[4];
        e.action = fields[5];
        e.details = fields[8];
        appendDynamicRecord(outLogs, count, capacity, e);
    }
    return count;
}

// ============================================================================
// 6. First-Run Bootstrap & Demo Data Seeding
// ============================================================================

void FileStorage::initializeOrSeedCoreData(UserManager& userManager,
                                           CategoryTree& categoryTree,
                                           ItemCatalog& itemCatalog) const {
    ensureDirectoryExists(dataDir_);

    bool loadedUsers = loadUsers(userManager);
    userManager.ensureDefaultAdmin();

    bool loadedCategories = loadCategories(categoryTree);
    if (!loadedCategories || categoryTree.getCategoryCount() == 0) {
        categoryTree.seedDefaultCategories();
        saveCategories(categoryTree);
    }

    // Seed sample Sellers & Bidders if only the default Admin exists
    if (!loadedUsers || userManager.getUserCount() <= 1) {
        User seller1, seller2;
        userManager.registerUser("ali_seller", "pass1234", "Ali Khan",
                                 "ali.seller@giki.edu.pk",
                                 "Favorite city?", "Islamabad",
                                 UserRole::SELLER, &seller1);
        userManager.registerUser("sara_auctions", "pass1234", "Sara Ahmed",
                                 "sara.auctions@giki.edu.pk",
                                 "First pet name?", "Milo",
                                 UserRole::SELLER, &seller2);
        userManager.verifyUser(seller1.userId);
        userManager.verifyUser(seller2.userId);

        User bidder1, bidder2;
        userManager.registerUser("hamza_bidder", "pass1234", "Hamza Tariq",
                                 "hamza.bidder@giki.edu.pk",
                                 "Favorite color?", "Blue",
                                 UserRole::BIDDER, &bidder1);
        userManager.registerUser("ayesha_buyer", "pass1234", "Ayesha Malik",
                                 "ayesha.buyer@giki.edu.pk",
                                 "Birth month?", "March",
                                 UserRole::BIDDER, &bidder2);
        userManager.verifyUser(bidder1.userId);
        userManager.verifyUser(bidder2.userId);

        saveUsers(userManager);
    }

    bool loadedItems = loadItems(itemCatalog);
    if (!loadedItems || itemCatalog.getItemCount() == 0) {
        const User* sellerA = userManager.findByUsername("ali_seller");
        const User* sellerB = userManager.findByUsername("sara_auctions");
        int sellerAId = (sellerA != nullptr) ? sellerA->userId : 1;
        string sellerAName = (sellerA != nullptr) ? sellerA->username : "admin";
        int sellerBId = (sellerB != nullptr) ? sellerB->userId : sellerAId;
        string sellerBName = (sellerB != nullptr) ? sellerB->username : sellerAName;

        const long long ONE_HOUR = 3600;
        const long long ONE_DAY  = 86400;

        itemCatalog.createListing(
            "MacBook Pro 16 M3 Pro",
            "18GB RAM, 512GB SSD, Space Black, lightly used with box.",
            findCategoryIdOrDefault(categoryTree, "Laptops & Computers", 1),
            "Laptops & Computers",
            sellerAId, sellerAName, 420000.0, 2 * ONE_DAY, true);

        itemCatalog.createListing(
            "iPhone 15 Pro Max 256GB",
            "PTA approved, Natural Titanium, 98% battery health.",
            findCategoryIdOrDefault(categoryTree, "Smartphones", 1),
            "Smartphones",
            sellerAId, sellerAName, 290000.0, 18 * ONE_HOUR, true);

        itemCatalog.createListing(
            "Sony Alpha A7 IV Mirrorless Camera",
            "Full-frame 33MP body with 28-70mm kit lens and 2 batteries.",
            findCategoryIdOrDefault(categoryTree, "Cameras & Audio", 1),
            "Cameras & Audio",
            sellerBId, sellerBName, 360000.0, 3 * ONE_DAY, false);

        itemCatalog.createListing(
            "Honda Civic RS Turbo 2022",
            "First owner, 24,000 km driven, bumper-to-bumper genuine.",
            findCategoryIdOrDefault(categoryTree, "Cars", 1),
            "Cars",
            sellerBId, sellerBName, 7800000.0, 5 * ONE_DAY, true);

        itemCatalog.createListing(
            "Vintage Mughal Silver Rupee Coin",
            "Authenticated 17th-century collector coin in protective slab.",
            findCategoryIdOrDefault(categoryTree, "Rare Coins", 1),
            "Rare Coins",
            sellerBId, sellerBName, 45000.0, 12 * ONE_HOUR, false);

        itemCatalog.createListing(
            "Ergonomic Mesh Executive Study Chair",
            "Adjustable lumbar support, aluminum base, ideal for long coding sessions.",
            findCategoryIdOrDefault(categoryTree, "Furniture", 1),
            "Furniture",
            sellerAId, sellerAName, 28000.0, 36 * ONE_HOUR, false);

        saveItems(itemCatalog);
    }
}
