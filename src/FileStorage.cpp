#ifndef FILE_STORAGE_CPP
#define FILE_STORAGE_CPP

#include "Models.cpp"
#include "BidHistory.cpp"
#include "BiddingEngine.cpp"
#include "CategoryTree.cpp"
#include "ItemCatalog.cpp"
#include "NotificationQueue.cpp"
#include "UserManager.cpp"

// Pipe-delimited ('|') file persistence for all system data.
class FileStorage {
private:
    string dataDir_;

    static void ensureDir(const string& dir) {
        if (!dir.empty()) {
            error_code ec;
            filesystem::create_directories(dir, ec);
        }
    }

    static bool parseInt(const string& s, int& out) {
        try { out = stoi(s); return true; } catch (...) { return false; }
    }

    static bool parseLL(const string& s, long long& out) {
        try { out = stoll(s); return true; } catch (...) { return false; }
    }

    static bool parseDouble(const string& s, double& out) {
        try { out = stod(s); return true; } catch (...) { return false; }
    }

    static bool parseBool(const string& s) {
        return s == "1" || s == "true" || s == "TRUE";
    }

    static int findCatId(const CategoryTree& tree, const string& name) {
        const CategoryNode* n = tree.findCategoryByName(name);
        return n ? n->data.categoryId : 1;
    }

    string buildFilePath(const string& filename) const {
        char last = dataDir_[dataDir_.length() - 1];
        return (last == '/' || last == '\\') ? (dataDir_ + filename) : (dataDir_ + "/" + filename);
    }

    int splitPipeLine(const string& line, string* outFields, int maxFields) const {
        string clean = line;
        if (!clean.empty() && clean.back() == '\r') clean.pop_back();
        if (clean.empty()) return 0;

        int n = 0;
        size_t start = 0;
        while (n < maxFields) {
            size_t pos = clean.find('|', start);
            if (pos == string::npos) {
                outFields[n++] = clean.substr(start);
                break;
            }
            outFields[n++] = clean.substr(start, pos - start);
            start = pos + 1;
            if (start == clean.length() && n < maxFields) {
                outFields[n++] = "";
                break;
            }
        }
        return n;
    }

public:
    FileStorage(const string& dataDirectory = "data")
        : dataDir_(dataDirectory.empty() ? "data" : dataDirectory) {}

    bool saveUsers(const UserManager& userManager) const {
        ensureDir(dataDir_);
        ofstream out(buildFilePath("users.txt"), ios::trunc);
        if (!out) return false;

        out << "# userId|username|password|fullName|email|securityQuestion|securityAnswer|role|status|isVerified|trustScore\n";
        User* users = nullptr;
        int count = userManager.exportAllUsers(users);
        for (int i = 0; i < count; i++) {
            const User& u = users[i];
            out << u.userId << '|' << sanitizeField(u.username) << '|' << sanitizeField(u.password) << '|'
                << sanitizeField(u.fullName) << '|' << sanitizeField(u.email) << '|'
                << sanitizeField(u.securityQuestion) << '|' << sanitizeField(u.securityAnswer) << '|'
                << roleToString(u.role) << '|' << userStatusToString(u.status) << '|'
                << (u.isVerified ? 1 : 0) << '|' << formatMoney(u.trustScore) << '\n';
        }
        delete[] users;
        return true;
    }

    bool loadUsers(UserManager& userManager) const {
        ifstream in(buildFilePath("users.txt"));
        if (!in) return false;

        userManager.clear();
        string line, f[12];
        while (getline(in, line)) {
            if (line.empty() || line[0] == '#' || line[0] == '\r') continue;
            if (splitPipeLine(line, f, 11) < 11) continue;
            int id;
            double trust;
            if (!parseInt(f[0], id) || !parseDouble(f[10], trust)) continue;
            userManager.insertLoadedUser(User{id, f[1], f[2], f[3], f[4], f[5], f[6],
                                              stringToRole(f[7]), stringToUserStatus(f[8]), parseBool(f[9]), trust});
        }
        return true;
    }

    bool saveCategories(const CategoryTree& categoryTree) const {
        ensureDir(dataDir_);
        ofstream out(buildFilePath("categories.txt"), ios::trunc);
        if (!out) return false;

        out << "# categoryId|parentCategoryId|name|description\n";
        CategoryInfo* cats = nullptr;
        int count = categoryTree.exportAllCategories(cats);
        for (int i = 0; i < count; i++) {
            out << cats[i].categoryId << '|' << cats[i].parentCategoryId << '|'
                << sanitizeField(cats[i].name) << '|' << sanitizeField(cats[i].description) << '\n';
        }
        delete[] cats;
        return true;
    }

    bool loadCategories(CategoryTree& categoryTree) const {
        ifstream in(buildFilePath("categories.txt"));
        if (!in) return false;

        categoryTree.clear();
        string line, f[6];
        while (getline(in, line)) {
            if (line.empty() || line[0] == '#' || line[0] == '\r') continue;
            if (splitPipeLine(line, f, 4) < 4) continue;
            int id, pid;
            if (!parseInt(f[0], id) || !parseInt(f[1], pid)) continue;
            categoryTree.insertLoadedCategory(CategoryInfo{id, pid, f[2], f[3]});
        }
        return true;
    }

    bool saveItems(const ItemCatalog& itemCatalog) const {
        ensureDir(dataDir_);
        ofstream out(buildFilePath("items.txt"), ios::trunc);
        if (!out) return false;

        out << "# itemId|title|description|categoryId|categoryName|sellerId|sellerUsername|basePrice|currentHighestBid|leadingBidderId|leadingBidderUsername|bidCount|createdAt|closingTime|status|isFeatured\n";
        AuctionItem* items = nullptr;
        int count = itemCatalog.exportAllItems(items);
        for (int i = 0; i < count; i++) {
            const AuctionItem& it = items[i];
            out << it.itemId << '|' << sanitizeField(it.title) << '|' << sanitizeField(it.description) << '|'
                << it.categoryId << '|' << sanitizeField(it.categoryName) << '|'
                << it.sellerId << '|' << sanitizeField(it.sellerUsername) << '|'
                << formatMoney(it.basePrice) << '|' << formatMoney(it.currentHighestBid) << '|'
                << it.leadingBidderId << '|' << sanitizeField(it.leadingBidderUsername) << '|'
                << it.bidCount << '|' << it.createdAt << '|' << it.closingTime << '|'
                << auctionStatusToString(it.status) << '|' << (it.isFeatured ? 1 : 0) << '\n';
        }
        delete[] items;
        return true;
    }

    bool loadItems(ItemCatalog& itemCatalog) const {
        ifstream in(buildFilePath("items.txt"));
        if (!in) return false;

        itemCatalog.clear();
        string line, f[18];
        while (getline(in, line)) {
            if (line.empty() || line[0] == '#' || line[0] == '\r') continue;
            if (splitPipeLine(line, f, 16) < 16) continue;
            AuctionItem it;
            if (!parseInt(f[0], it.itemId) || !parseInt(f[3], it.categoryId) || !parseInt(f[5], it.sellerId) ||
                !parseDouble(f[7], it.basePrice) || !parseDouble(f[8], it.currentHighestBid) ||
                !parseInt(f[9], it.leadingBidderId) || !parseInt(f[11], it.bidCount) ||
                !parseLL(f[12], it.createdAt) || !parseLL(f[13], it.closingTime)) continue;
            it.title = f[1];
            it.description = f[2];
            it.categoryName = f[4];
            it.sellerUsername = f[6];
            it.leadingBidderUsername = f[10].empty() ? "None" : f[10];
            it.status = stringToAuctionStatus(f[14]);
            it.isFeatured = parseBool(f[15]);
            itemCatalog.insertLoadedItem(it);
        }
        return true;
    }

    bool saveBidState(const BidHistory& bidHistory) const {
        ensureDir(dataDir_);
        ofstream outBids(buildFilePath("bids.txt"), ios::trunc);
        if (!outBids) return false;

        outBids << "# bidId|itemId|bidderId|bidderUsername|amount|timestamp|isRetracted\n";
        Bid* bids = nullptr;
        int bidCount = bidHistory.exportAllBids(bids);
        for (int i = 0; i < bidCount; i++) {
            const Bid& b = bids[i];
            outBids << b.bidId << '|' << b.itemId << '|' << b.bidderId << '|'
                    << sanitizeField(b.bidderUsername) << '|' << formatMoney(b.amount) << '|'
                    << b.timestamp << '|' << (b.isRetracted ? 1 : 0) << '\n';
        }
        delete[] bids;

        ofstream outLogs(buildFilePath("audit_logs.txt"), ios::trunc);
        if (!outLogs) return false;

        outLogs << "# logId|bidId|itemId|userId|username|action|amount|timestamp|details\n";
        AuditLogEntry* logs = nullptr;
        int logCount = bidHistory.exportAllAuditLogs(logs);
        for (int i = 0; i < logCount; i++) {
            const AuditLogEntry& e = logs[i];
            outLogs << e.logId << '|' << e.bidId << '|' << e.itemId << '|' << e.userId << '|'
                    << sanitizeField(e.username) << '|' << sanitizeField(e.action) << '|'
                    << formatMoney(e.amount) << '|' << e.timestamp << '|' << sanitizeField(e.details) << '\n';
        }
        delete[] logs;
        return true;
    }

    bool loadBidState(BidHistory& bidHistory, BiddingEngine& biddingEngine) const {
        bidHistory.clear();
        biddingEngine.clear();

        ifstream inBids(buildFilePath("bids.txt"));
        if (inBids) {
            string line, f[8];
            while (getline(inBids, line)) {
                if (line.empty() || line[0] == '#' || line[0] == '\r') continue;
                if (splitPipeLine(line, f, 7) < 7) continue;
                Bid b;
                if (!parseInt(f[0], b.bidId) || !parseInt(f[1], b.itemId) || !parseInt(f[2], b.bidderId) ||
                    !parseDouble(f[4], b.amount) || !parseLL(f[5], b.timestamp)) continue;
                b.bidderUsername = f[3];
                b.isRetracted = parseBool(f[6]);
                bidHistory.loadSavedBid(b);
                biddingEngine.loadHistoricalBid(b);
            }
        }

        // Load audit logs into a temporary array, then push in reverse so newest stays on top of stack.
        ifstream inLogs(buildFilePath("audit_logs.txt"));
        if (inLogs) {
            int cap = 16, count = 0;
            AuditLogEntry* logs = new AuditLogEntry[cap];
            string line, f[10];
            while (getline(inLogs, line)) {
                if (line.empty() || line[0] == '#' || line[0] == '\r') continue;
                if (splitPipeLine(line, f, 9) < 9) continue;
                AuditLogEntry e;
                if (!parseInt(f[0], e.logId) || !parseInt(f[1], e.bidId) || !parseInt(f[2], e.itemId) ||
                    !parseInt(f[3], e.userId) || !parseDouble(f[6], e.amount) || !parseLL(f[7], e.timestamp)) continue;
                e.username = f[4];
                e.action = f[5];
                e.details = f[8];
                if (count >= cap) growArray(logs, count, cap);
                logs[count++] = e;
            }
            for (int i = count - 1; i >= 0; i--) bidHistory.loadSavedAuditLog(logs[i]);
            delete[] logs;
        }
        return true;
    }

    bool saveNotificationState(const NotificationQueue& notificationQueue) const {
        ensureDir(dataDir_);
        ofstream out(buildFilePath("notifications.txt"), ios::trunc);
        if (!out) return false;

        out << "# notificationId|recipientUserId|relatedItemId|type|message|timestamp|isRead\n";
        Notification* list = nullptr;
        int count = notificationQueue.exportAllNotifications(list);
        for (int i = 0; i < count; i++) {
            const Notification& n = list[i];
            out << n.notificationId << '|' << n.recipientUserId << '|' << n.relatedItemId << '|'
                << notificationTypeToString(n.type) << '|' << sanitizeField(n.message) << '|'
                << n.timestamp << '|' << (n.isRead ? 1 : 0) << '\n';
        }
        delete[] list;
        return true;
    }

    bool loadNotificationState(NotificationQueue& notificationQueue) const {
        ifstream in(buildFilePath("notifications.txt"));
        if (!in) return false;

        string line, f[8];
        while (getline(in, line)) {
            if (line.empty() || line[0] == '#' || line[0] == '\r') continue;
            if (splitPipeLine(line, f, 7) < 7) continue;
            Notification n;
            if (!parseInt(f[0], n.notificationId) || !parseInt(f[1], n.recipientUserId) ||
                !parseInt(f[2], n.relatedItemId) || !parseLL(f[5], n.timestamp)) continue;
            n.type = stringToNotificationType(f[3]);
            n.message = f[4];
            n.isRead = parseBool(f[6]);
            notificationQueue.loadSavedNotification(n);
        }
        return true;
    }

    bool saveTransactions(const Transaction* transactions, int count) const {
        ensureDir(dataDir_);
        ofstream out(buildFilePath("transactions.txt"), ios::trunc);
        if (!out) return false;

        out << "# transactionId|itemId|itemTitle|sellerId|sellerUsername|buyerId|buyerUsername|finalPrice|timestamp|isDisputed|disputeNote\n";
        for (int i = 0; i < count; i++) {
            const Transaction& t = transactions[i];
            out << t.transactionId << '|' << t.itemId << '|' << sanitizeField(t.itemTitle) << '|'
                << t.sellerId << '|' << sanitizeField(t.sellerUsername) << '|'
                << t.buyerId << '|' << sanitizeField(t.buyerUsername) << '|'
                << formatMoney(t.finalPrice) << '|' << t.timestamp << '|'
                << (t.isDisputed ? 1 : 0) << '|' << sanitizeField(t.disputeNote) << '\n';
        }
        return true;
    }

    int loadTransactions(Transaction*& outTransactions) const {
        outTransactions = nullptr;
        ifstream in(buildFilePath("transactions.txt"));
        if (!in) return 0;

        int cap = 16, count = 0;
        outTransactions = new Transaction[cap];
        string line, f[12];
        while (getline(in, line)) {
            if (line.empty() || line[0] == '#' || line[0] == '\r') continue;
            if (splitPipeLine(line, f, 11) < 11) continue;
            Transaction t;
            if (!parseInt(f[0], t.transactionId) || !parseInt(f[1], t.itemId) ||
                !parseInt(f[3], t.sellerId) || !parseInt(f[5], t.buyerId) ||
                !parseDouble(f[7], t.finalPrice) || !parseLL(f[8], t.timestamp)) continue;
            t.itemTitle = f[2];
            t.sellerUsername = f[4];
            t.buyerUsername = f[6];
            t.isDisputed = parseBool(f[9]);
            t.disputeNote = f[10];
            if (count >= cap) growArray(outTransactions, count, cap);
            outTransactions[count++] = t;
        }
        if (count == 0) { delete[] outTransactions; outTransactions = nullptr; }
        return count;
    }

    void initializeOrSeedCoreData(UserManager& userManager, CategoryTree& categoryTree,
                                  ItemCatalog& itemCatalog) const {
        ensureDir(dataDir_);
        bool loadedUsers = loadUsers(userManager);
        userManager.ensureDefaultAdmin();

        if (!loadCategories(categoryTree) || categoryTree.getCategoryCount() == 0) {
            categoryTree.seedDefaultCategories();
            saveCategories(categoryTree);
        }

        if (!loadedUsers || userManager.getUserCount() <= 1) {
            User u;
            if (userManager.registerUser("ali_seller", "pass1234", "Ali Khan", "ali.seller@giki.edu.pk", "Favorite city?", "Islamabad", UserRole::SELLER, &u))
                userManager.verifyUser(u.userId);
            if (userManager.registerUser("sara_auctions", "pass1234", "Sara Ahmed", "sara.auctions@giki.edu.pk", "First pet name?", "Milo", UserRole::SELLER, &u))
                userManager.verifyUser(u.userId);
            if (userManager.registerUser("hamza_bidder", "pass1234", "Hamza Tariq", "hamza.bidder@giki.edu.pk", "Favorite color?", "Blue", UserRole::BIDDER, &u))
                userManager.verifyUser(u.userId);
            if (userManager.registerUser("ayesha_buyer", "pass1234", "Ayesha Malik", "ayesha.buyer@giki.edu.pk", "Birth month?", "March", UserRole::BIDDER, &u))
                userManager.verifyUser(u.userId);
            saveUsers(userManager);
        }

        if (!loadItems(itemCatalog) || itemCatalog.getItemCount() == 0) {
            const User* sA = userManager.findByUsername("ali_seller");
            const User* sB = userManager.findByUsername("sara_auctions");
            int sAId = sA ? sA->userId : 1;
            string sAName = sA ? sA->username : "admin";
            int sBId = sB ? sB->userId : sAId;
            string sBName = sB ? sB->username : sAName;

            const long long HR = 3600, DAY = 86400;
            itemCatalog.createListing("MacBook Pro 16 M3 Pro", "18GB RAM, 512GB SSD, Space Black, lightly used with box.",
                                      findCatId(categoryTree, "Laptops & Computers"), "Laptops & Computers", sAId, sAName, 420000.0, 2 * DAY, true);
            itemCatalog.createListing("iPhone 15 Pro Max 256GB", "PTA approved, Natural Titanium, 98% battery health.",
                                      findCatId(categoryTree, "Smartphones"), "Smartphones", sAId, sAName, 290000.0, 18 * HR, true);
            itemCatalog.createListing("Sony Alpha A7 IV Mirrorless Camera", "Full-frame 33MP body with 28-70mm kit lens and 2 batteries.",
                                      findCatId(categoryTree, "Cameras & Audio"), "Cameras & Audio", sBId, sBName, 360000.0, 3 * DAY, false);
            itemCatalog.createListing("Honda Civic RS Turbo 2022", "First owner, 24,000 km driven, bumper-to-bumper genuine.",
                                      findCatId(categoryTree, "Cars"), "Cars", sBId, sBName, 7800000.0, 5 * DAY, true);
            itemCatalog.createListing("Vintage Mughal Silver Rupee Coin", "Authenticated 17th-century collector coin in protective slab.",
                                      findCatId(categoryTree, "Rare Coins"), "Rare Coins", sBId, sBName, 45000.0, 12 * HR, false);
            itemCatalog.createListing("Ergonomic Mesh Executive Study Chair", "Adjustable lumbar support, aluminum base, ideal for long coding sessions.",
                                      findCatId(categoryTree, "Furniture"), "Furniture", sAId, sAName, 28000.0, 36 * HR, false);
            saveItems(itemCatalog);
        }
    }
};

#endif
