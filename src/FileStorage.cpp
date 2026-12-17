#ifndef FILE_STORAGE_CPP
#define FILE_STORAGE_CPP

#include "Models.cpp"
#include "UserManager.cpp"
#include "CategoryTree.cpp"
#include "ItemCatalog.cpp"
#include "BiddingEngine.cpp"
#include "BidHistory.cpp"
#include "NotificationQueue.cpp"

class FileStorage {
public:
    string dir;
    FileStorage(string d = "data") { dir = d; }

    int splitLine(string line, string f[], int maxF) {
        int len = (int)line.length();
        if (len > 0 && line[len - 1] == '\r') line = line.substr(0, len - 1);
        int n = 0, start = 0;
        len = (int)line.length();
        for (int i = 0; i <= len && n < maxF; i++) {
            if (i == len || line[i] == '|') {
                f[n++] = line.substr(start, i - start);
                start = i + 1;
            }
        }
        return n;
    }

    void saveCategoryRec(ofstream& out, CategoryNode* node) {
        if (node == NULL) return;
        if (node->data.id > 0) {
            out << node->data.id << "|" << node->data.parentId << "|" << node->data.name << "\n";
        }
        for (CategoryNode* c = node->firstChild; c != NULL; c = c->nextSibling) {
            saveCategoryRec(out, c);
        }
    }

    void saveAll(UserManager& um, CategoryTree& ct, ItemCatalog& ic, BidHistory& bh, NotificationQueue& nq) {
#ifdef _WIN32
        system(("mkdir \"" + dir + "\" >nul 2>nul").c_str());
#else
        system(("mkdir -p \"" + dir + "\" >/dev/null 2>&1").c_str());
#endif
        ofstream fu((dir + "/users.txt").c_str());
        for (int i = 0; i < um.count; i++) {
            User& u = um.users[i];
            fu << u.id << "|" << u.username << "|" << u.password << "|" << u.fullName
               << "|" << (int)u.role << "|" << (int)u.status << "|" << (u.verified ? 1 : 0) << "\n";
        }
        ofstream fc((dir + "/categories.txt").c_str());
        saveCategoryRec(fc, ct.root);

        ofstream fi((dir + "/items.txt").c_str());
        for (int i = 0; i < ic.count; i++) {
            AuctionItem& it = ic.items[i];
            fi << it.id << "|" << it.title << "|" << it.categoryId << "|" << it.categoryName
               << "|" << it.sellerId << "|" << it.sellerName << "|" << formatMoney(it.basePrice)
               << "|" << formatMoney(it.highestBid) << "|" << it.leaderId << "|" << it.leaderName
               << "|" << it.bidCount << "|" << it.closingTime << "|" << (int)it.status << "\n";
        }
        ofstream fb((dir + "/bids.txt").c_str());
        for (BidHistoryNode* cur = bh.head; cur != NULL; cur = cur->next) {
            Bid& b = cur->data;
            fb << b.id << "|" << b.itemId << "|" << b.bidderId << "|" << b.bidderName
               << "|" << formatMoney(b.amount) << "|" << b.timestamp << "|" << (b.retracted ? 1 : 0) << "\n";
        }
        ofstream fn((dir + "/notifications.txt").c_str());
        for (int i = 0; i < nq.inboxCount; i++) {
            Notification& n = nq.inbox[i];
            fn << n.id << "|" << n.userId << "|" << n.message << "|" << (n.isRead ? 1 : 0) << "\n";
        }
    }

    void loadAll(UserManager& um, CategoryTree& ct, ItemCatalog& ic, BiddingEngine& be, BidHistory& bh, NotificationQueue& nq) {
        string line, f[15];

        ifstream fu((dir + "/users.txt").c_str());
        while (getline(fu, line)) {
            if (line.length() == 0 || line[0] == '#') continue;
            if (splitLine(line, f, 7) < 7 || um.count >= MAX) continue;
            User u;
            u.id = atoi(f[0].c_str()); u.username = f[1]; u.password = f[2]; u.fullName = f[3];
            u.role = (UserRole)atoi(f[4].c_str()); u.status = (UserStatus)atoi(f[5].c_str());
            u.verified = (atoi(f[6].c_str()) == 1);
            if (u.id > 0) {
                um.users[um.count++] = u;
                if (u.id >= um.nextId) um.nextId = u.id + 1;
            }
        }

        ifstream fc((dir + "/categories.txt").c_str());
        while (getline(fc, line)) {
            if (line.length() == 0 || line[0] == '#') continue;
            if (splitLine(line, f, 3) < 3) continue;
            int id = atoi(f[0].c_str()), pid = atoi(f[1].c_str());
            if (id > 0) ct.addCategory(pid, f[2], id);
        }

        ifstream fi((dir + "/items.txt").c_str());
        while (getline(fi, line)) {
            if (line.length() == 0 || line[0] == '#') continue;
            if (splitLine(line, f, 13) < 13 || ic.count >= MAX) continue;
            AuctionItem it;
            it.id = atoi(f[0].c_str()); it.title = f[1]; it.categoryId = atoi(f[2].c_str());
            it.categoryName = f[3]; it.sellerId = atoi(f[4].c_str()); it.sellerName = f[5];
            it.basePrice = atof(f[6].c_str()); it.highestBid = atof(f[7].c_str());
            it.leaderId = atoi(f[8].c_str()); it.leaderName = f[9];
            it.bidCount = atoi(f[10].c_str()); it.closingTime = atoll(f[11].c_str());
            it.status = (AuctionStatus)atoi(f[12].c_str());
            if (it.id > 0) {
                ic.items[ic.count++] = it;
                if (it.id >= ic.nextId) ic.nextId = it.id + 1;
            }
        }

        ifstream fb((dir + "/bids.txt").c_str());
        while (getline(fb, line)) {
            if (line.length() == 0 || line[0] == '#') continue;
            if (splitLine(line, f, 7) < 7) continue;
            Bid b;
            b.id = atoi(f[0].c_str()); b.itemId = atoi(f[1].c_str()); b.bidderId = atoi(f[2].c_str());
            b.bidderName = f[3]; b.amount = atof(f[4].c_str()); b.timestamp = atoll(f[5].c_str());
            b.retracted = (atoi(f[6].c_str()) == 1);
            if (b.id > 0) {
                bh.recordBid(b, false);
                if (!b.retracted) be.insertBid(b.itemId, b);
            }
        }

        ifstream fn((dir + "/notifications.txt").c_str());
        while (getline(fn, line)) {
            if (line.length() == 0 || line[0] == '#') continue;
            if (splitLine(line, f, 4) < 4 || nq.inboxCount >= MAX) continue;
            Notification n;
            n.id = atoi(f[0].c_str()); n.userId = atoi(f[1].c_str());
            n.message = f[2]; n.isRead = (atoi(f[3].c_str()) == 1);
            if (n.id > 0) {
                nq.inbox[nq.inboxCount++] = n;
                if (n.id >= nq.nextNotifId) nq.nextNotifId = n.id + 1;
            }
        }

        // Seed default demo data if empty.
        if (um.findByName("admin") == NULL) um.registerUser("admin", "admin123", "System Admin", ROLE_ADMIN);
        if (um.count <= 1) {
            um.registerUser("ali_seller", "pass1234", "Ali Khan", ROLE_SELLER);
            um.registerUser("hamza_bidder", "pass1234", "Hamza Tariq", ROLE_BIDDER);
        }
        if (ct.count == 0) ct.seedDefaults();
        if (ic.count == 0) {
            User* s = um.findByName("ali_seller");
            int sid = (s != NULL) ? s->id : 1;
            string sname = (s != NULL) ? s->username : "admin";
            ic.createListing("MacBook Pro 16", 2, "Laptops", sid, sname, 420000, 48);
            ic.createListing("iPhone 15 Pro", 3, "Smartphones", sid, sname, 290000, 24);
            ic.createListing("Honda Civic 2022", 5, "Cars", sid, sname, 7800000, 72);
            ic.createListing("Study Chair", 8, "Furniture", sid, sname, 28000, 36);
        }
        saveAll(um, ct, ic, bh, nq);
    }
};

#endif
