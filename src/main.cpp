#include "Models.cpp"
#include "UserManager.cpp"
#include "CategoryTree.cpp"
#include "ItemCatalog.cpp"
#include "BiddingEngine.cpp"
#include "BidHistory.cpp"
#include "NotificationQueue.cpp"
#include "FileStorage.cpp"

UserManager um;
CategoryTree ct;
ItemCatalog ic;
BiddingEngine be;
BidHistory bh;
NotificationQueue nq;
FileStorage fs("data");
User* currentUser = NULL;

void printItems(AuctionItem arr[], int n) {
    if (n <= 0) { cout << "(No items found.)" << endl; return; }
    long long now = nowTime();
    cout << "ID | Title | Category | Base(PKR) | Top Bid | Bids | Hrs | Status" << endl;
    for (int i = 0; i < n; i++) {
        long long hrs = (arr[i].closingTime > now) ? (arr[i].closingTime - now) / 3600 : 0;
        string top = (arr[i].bidCount > 0) ? formatMoney(arr[i].highestBid) : "-";
        cout << arr[i].id << " | " << arr[i].title << " | " << arr[i].categoryName
             << " | " << formatMoney(arr[i].basePrice) << " | " << top
             << " | " << arr[i].bidCount << " | " << hrs << " | " << statusStr(arr[i].status) << endl;
    }
}

void closeAuction(int itemId) {
    AuctionItem* item = ic.findById(itemId);
    if (item == NULL || item->status != AUCTION_ACTIVE) return;
    Bid win;
    bool sold = be.extractWinner(itemId, win);
    item->status = AUCTION_CLOSED;
    nq.clearWatchForItem(itemId);
    if (sold) {
        nq.enqueueAlert(win.bidderId, "You won '" + item->title + "' for PKR " + formatMoney(win.amount));
        nq.enqueueAlert(item->sellerId, "Item '" + item->title + "' sold to @" + win.bidderName + " for PKR " + formatMoney(win.amount));
        bh.logAudit(win.bidderName, item->id, "AUCTION_SOLD", win.amount);
        cout << "Auction #" << item->id << " SOLD to @" << win.bidderName << " for PKR " << formatMoney(win.amount) << "." << endl;
    } else {
        nq.enqueueAlert(item->sellerId, "Auction '" + item->title + "' closed with 0 bids.");
        bh.logAudit(item->sellerName, item->id, "AUCTION_CLOSED", 0);
        cout << "Auction #" << item->id << " closed with 0 bids." << endl;
    }
    nq.dispatchAlerts();
    fs.saveAll(um, ct, ic, bh, nq);
}

void bidderMenu() {
    nq.dispatchAlerts();
    cout << endl << "=== BIDDER MENU (@" << currentUser->username << ") ===" << endl;
    cout << "1. Browse Categories (Binary Tree DFS & BFS)" << endl;
    cout << "2. Search, Sort (Merge/Insertion/Bubble) & Binary Search" << endl;
    cout << "3. Place Bid" << endl;
    cout << "4. View Bid History (Doubly LL)" << endl;
    cout << "5. Retract Last Bid (Undo Stack)" << endl;
    cout << "6. Watchlist (Singly LL)" << endl;
    cout << "7. Notifications (Queue)" << endl;
    cout << "0. Logout" << endl;
    cout << "Choice: ";
    int ch; cin >> ch;

    if (ch == 1) {
        ct.printDFS(ct.root, 0);
        cout << "BFS Level Order:" << endl;
        ct.printBFS();
        cout << "Category ID (0=All): "; int cid; cin >> cid;
        int ids[MAX], idN = 0;
        if (cid > 0) ct.collectSubtreeIds(ct.findById(ct.root, cid), ids, idN);
        AuctionItem res[MAX]; int rn = 0;
        for (int i = 0; i < ic.count; i++) {
            if (ic.items[i].status != AUCTION_ACTIVE) continue;
            bool ok = (cid == 0);
            for (int k = 0; k < idN; k++) if (ids[k] == ic.items[i].categoryId) ok = true;
            if (ok) res[rn++] = ic.items[i];
        }
        printItems(res, rn);
    } else if (ch == 2) {
        cout << "1. Keyword Search & Sort | 2. Binary Search by Item ID" << endl;
        cout << "Mode: ";
        int m; cin >> m;
        if (m == 2) {
            cout << "Item ID: "; int id; cin >> id;
            AuctionItem copy[MAX];
            for (int i = 0; i < ic.count; i++) copy[i] = ic.items[i];
            // Sort by ID first so binary search works correctly.
            ic.mergeSort(copy, 0, ic.count - 1, 3, true);
            int idx = ic.binarySearch(copy, 0, ic.count - 1, id);
            if (idx >= 0) printItems(&copy[idx], 1); else cout << "Not found." << endl;
        } else {
            cin.ignore();
            cout << "Keyword (blank=all): "; string kw; getline(cin, kw);
            kw = toLowerStr(kw);
            AuctionItem res[MAX]; int rn = 0;
            for (int i = 0; i < ic.count; i++) {
                if (ic.items[i].status != AUCTION_ACTIVE) continue;
                if (kw.length() == 0 || toLowerStr(ic.items[i].title).find(kw) != (size_t)-1) {
                    res[rn++] = ic.items[i];
                }
            }
            if (rn > 1) {
                cout << "Sort By (1=Price, 2=Bids): "; int f; cin >> f;
                cout << "Algo (1=Merge, 2=Insertion, 3=Bubble): "; int a; cin >> a;
                cout << "Order (1=Asc, 2=Desc): "; int o; cin >> o;
                bool asc = (o != 2);
                if (a == 2) ic.insertionSort(res, rn, f, asc);
                else if (a == 3) ic.bubbleSort(res, rn, f, asc);
                else ic.mergeSort(res, 0, rn - 1, f, asc);
            }
            printItems(res, rn);
        }
    } else if (ch == 3) {
        printItems(ic.items, ic.count);
        cout << "Item ID: "; int id; cin >> id;
        AuctionItem* it = ic.findById(id);
        if (it == NULL) { cout << "Item not found." << endl; return; }
        cout << "Bid Amount (PKR): "; double amt; cin >> amt;
        Bid created; int prevLeader = -1;
        if (be.placeBid(*it, *currentUser, amt, created, prevLeader)) {
            bh.recordBid(created);
            if (prevLeader > 0) nq.enqueueAlert(prevLeader, "Outbid on '" + it->title + "' by @" + currentUser->username);
            fs.saveAll(um, ct, ic, bh, nq);
            cout << "Bid #" << created.id << " placed!" << endl;
        } else {
            cout << "Bid rejected (must exceed base/highest bid on an active item)." << endl;
        }
    } else if (ch == 4) {
        cout << "1. My Bids | 2. Item Bids (Forward) | 3. Item Bids (Reverse)" << endl;
        cout << "Choice: ";
        int h; cin >> h;
        if (h == 1) bh.printUserHistory(currentUser->id);
        else { cout << "Item ID: "; int id; cin >> id; bh.printItemHistory(id, h == 3); }
    } else if (ch == 5) {
        cout << "Item ID to retract last bid: "; int id; cin >> id;
        AuctionItem* it = ic.findById(id);
        Bid ret;
        if (it != NULL && it->status == AUCTION_ACTIVE && bh.retractLastBid(currentUser->id, id, ret)) {
            be.removeBid(*it, ret.id);
            fs.saveAll(um, ct, ic, bh, nq);
            cout << "Retracted Bid #" << ret.id << "." << endl;
        } else cout << "No active bid to retract." << endl;
    } else if (ch == 6) {
        cout << "1. View | 2. Add | 3. Remove" << endl;
        cout << "Choice: "; int w; cin >> w;
        if (w == 1) {
            AuctionItem res[MAX]; int rn = 0;
            for (WatchNode* cur = nq.wHead; cur != NULL; cur = cur->next) {
                if (cur->userId == currentUser->id) {
                    AuctionItem* it = ic.findById(cur->itemId);
                    if (it != NULL) res[rn++] = *it;
                }
            }
            printItems(res, rn);
        } else if (w == 2) {
            cout << "Item ID: "; int id; cin >> id;
            cout << (nq.addWatch(currentUser->id, id) ? "Added." : "Already in watchlist.") << endl;
        } else if (w == 3) {
            cout << "Item ID: "; int id; cin >> id;
            cout << (nq.removeWatch(currentUser->id, id) ? "Removed." : "Not found.") << endl;
        }
    } else if (ch == 7) {
        nq.showInbox(currentUser->id);
        fs.saveAll(um, ct, ic, bh, nq);
    } else if (ch == 0) {
        currentUser = NULL;
    }
}

void sellerMenu() {
    nq.dispatchAlerts();
    cout << endl << "=== SELLER MENU (@" << currentUser->username << ") ===" << endl;
    cout << "1. Create Listing" << endl;
    cout << "2. My Listings" << endl;
    cout << "3. Update/Cancel Listing" << endl;
    cout << "4. Close Auction Now" << endl;
    cout << "5. Notifications" << endl;
    cout << "0. Logout" << endl;
    cout << "Choice: ";
    int ch; cin >> ch;

    if (ch == 1) {
        ct.printDFS(ct.root, 0);
        cout << "Category ID: "; int cid; cin >> cid;
        CategoryNode* cn = ct.findById(ct.root, cid);
        if (cn == NULL || cid <= 0) { cout << "Invalid category." << endl; return; }
        cin.ignore();
        cout << "Title: "; string title; getline(cin, title);
        cout << "Base Price (PKR): "; double price; cin >> price;
        cout << "Duration (hours): "; long long hrs; cin >> hrs;
        int id = ic.createListing(title, cid, cn->data.name, currentUser->id, currentUser->username, price, hrs);
        if (id > 0) { fs.saveAll(um, ct, ic, bh, nq); cout << "Created Item #" << id << "." << endl; }
    } else if (ch == 2) {
        AuctionItem mine[MAX]; int mn = 0;
        for (int i = 0; i < ic.count; i++) if (ic.items[i].sellerId == currentUser->id) mine[mn++] = ic.items[i];
        printItems(mine, mn);
    } else if (ch == 3) {
        cout << "1. Update Price | 2. Cancel Listing" << endl;
        cout << "Action: "; int a; cin >> a;
        cout << "Item ID: "; int id; cin >> id;
        AuctionItem* it = ic.findById(id);
        if (it == NULL || it->sellerId != currentUser->id || it->status != AUCTION_ACTIVE) {
            cout << "Cannot modify listing." << endl; return;
        }
        if (a == 1 && it->bidCount == 0) { cout << "New Base Price: "; cin >> it->basePrice; }
        else if (a == 2 && it->bidCount == 0) { it->status = AUCTION_CANCELLED; }
        fs.saveAll(um, ct, ic, bh, nq);
        cout << "Updated." << endl;
    } else if (ch == 4) {
        cout << "Item ID to close: "; int id; cin >> id;
        AuctionItem* it = ic.findById(id);
        if (it != NULL && it->sellerId == currentUser->id) closeAuction(id);
        else cout << "Invalid item." << endl;
    } else if (ch == 5) {
        nq.showInbox(currentUser->id);
        fs.saveAll(um, ct, ic, bh, nq);
    } else if (ch == 0) {
        currentUser = NULL;
    }
}

void adminMenu() {
    cout << endl << "=== ADMIN MENU (@" << currentUser->username << ") ===" << endl;
    cout << "1. Manage Users" << endl;
    cout << "2. Moderate Listings" << endl;
    cout << "3. Manage Categories" << endl;
    cout << "4. Audit Trail (Stack)" << endl;
    cout << "5. Summary Report" << endl;
    cout << "0. Logout" << endl;
    cout << "Choice: ";
    int ch; cin >> ch;

    if (ch == 1) {
        for (int i = 0; i < um.count; i++) {
            cout << "#" << um.users[i].id << " @" << um.users[i].username << " [" << roleStr(um.users[i].role)
                 << "] " << (um.users[i].status == USER_SUSPENDED ? "SUSPENDED" : "ACTIVE") << endl;
        }
        cout << "1=Suspend | 2=Activate | 3=Delete | 0=Back: "; int a; cin >> a;
        if (a == 0) return;
        cout << "User ID: "; int id; cin >> id;
        User* u = um.findById(id);
        if (a == 1 && u != NULL && u->role != ROLE_ADMIN) u->status = USER_SUSPENDED;
        else if (a == 2 && u != NULL) u->status = USER_ACTIVE;
        else if (a == 3) um.deleteUser(id);
        fs.saveAll(um, ct, ic, bh, nq);
    } else if (ch == 2) {
        printItems(ic.items, ic.count);
        cout << "1=Flag | 2=Approve | 3=Remove | 0=Back: "; int a; cin >> a;
        if (a == 0) return;
        cout << "Item ID: "; int id; cin >> id;
        AuctionItem* it = ic.findById(id);
        if (a == 1 && it != NULL) it->status = AUCTION_FLAGGED;
        else if (a == 2 && it != NULL) it->status = AUCTION_ACTIVE;
        else if (a == 3) ic.removeById(id);
        bh.logAudit(currentUser->username, id, "ADMIN_MOD", 0);
        fs.saveAll(um, ct, ic, bh, nq);
    } else if (ch == 3) {
        ct.printDFS(ct.root, 0);
        cout << "1=Add Category | 2=Remove Category | 0=Back: "; int a; cin >> a;
        if (a == 1) {
            cout << "Parent ID (0=Root): "; int pid; cin >> pid;
            cin.ignore();
            cout << "Name: "; string name; getline(cin, name);
            ct.addCategory(pid, name);
            fs.saveAll(um, ct, ic, bh, nq);
        } else if (a == 2) {
            cout << "Category ID: "; int cid; cin >> cid;
            ct.removeCategory(cid);
            fs.saveAll(um, ct, ic, bh, nq);
        }
    } else if (ch == 4) {
        bh.printAuditLogs();
    } else if (ch == 5) {
        cout << endl << "--- SYSTEM REPORT ---" << endl;
        cout << "Users: " << um.count << " | Categories: " << ct.count << " | Listings: " << ic.count << endl;
        printItems(ic.items, ic.count);
    } else if (ch == 0) {
        currentUser = NULL;
    }
}

int main() {
    fs.loadAll(um, ct, ic, be, bh, nq);

    while (cin.good()) {
        // Queue expired active auctions and close them in FIFO order.
        long long now = nowTime();
        for (int i = 0; i < ic.count; i++) {
            if (ic.items[i].status == AUCTION_ACTIVE && ic.items[i].closingTime > 0 && now >= ic.items[i].closingTime) {
                nq.enqueueClose(ic.items[i].id);
            }
        }
        int expId;
        while (nq.dequeueClose(expId)) closeAuction(expId);

        if (currentUser == NULL) {
            cout << endl << "=== ONLINE AUCTION SYSTEM ===" << endl;
            cout << "Demo: admin/admin123 | ali_seller/pass1234 | hamza_bidder/pass1234" << endl;
            cout << "1. Login | 2. Register | 0. Exit" << endl;
            cout << "Choice: ";
            int ch;
            if (!(cin >> ch) || ch == 0) break;
            if (ch == 1) {
                string u, p;
                cout << "Username: "; cin >> u;
                cout << "Password: "; cin >> p;
                currentUser = um.login(u, p);
                if (currentUser == NULL) cout << "Login failed." << endl;
            } else if (ch == 2) {
                int r; string u, p, fn;
                cout << "Role (1=Bidder, 2=Seller): "; cin >> r;
                cout << "Username: "; cin >> u;
                cout << "Password: "; cin >> p;
                cin.ignore();
                cout << "Full Name: "; getline(cin, fn);
                cout << (um.registerUser(u, p, fn, (r == 2) ? ROLE_SELLER : ROLE_BIDDER)
                         ? "Registered! You can now login." : "Registration failed.") << endl;
                fs.saveAll(um, ct, ic, bh, nq);
            }
        } else if (currentUser->role == ROLE_BIDDER) {
            bidderMenu();
        } else if (currentUser->role == ROLE_SELLER) {
            sellerMenu();
        } else {
            adminMenu();
        }
    }

    fs.saveAll(um, ct, ic, bh, nq);
    cout << "Goodbye!" << endl;
    return 0;
}
