#ifndef MODELS_CPP
#define MODELS_CPP

#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

using namespace std;

#define MAX 200

enum UserRole { ROLE_BIDDER = 0, ROLE_SELLER = 1, ROLE_ADMIN = 2 };
enum UserStatus { USER_ACTIVE = 0, USER_SUSPENDED = 1 };
enum AuctionStatus { AUCTION_ACTIVE = 0, AUCTION_CLOSED = 1, AUCTION_CANCELLED = 2, AUCTION_FLAGGED = 3 };

long long nowTime() {
    return (long long)time(NULL);
}

string toLowerStr(string s) {
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] >= 'A' && s[i] <= 'Z') s[i] = (char)(s[i] - 'A' + 'a');
    }
    return s;
}

string formatMoney(double val) {
    long long cents = (long long)(val * 100.0 + 0.5);
    long long whole = cents / 100;
    long long rem = cents % 100;
    return to_string(whole) + "." + (rem < 10 ? "0" : "") + to_string(rem);
}

string roleStr(UserRole r) {
    if (r == ROLE_SELLER) return "SELLER";
    if (r == ROLE_ADMIN) return "ADMIN";
    return "BIDDER";
}

string statusStr(AuctionStatus s) {
    if (s == AUCTION_CLOSED) return "CLOSED";
    if (s == AUCTION_CANCELLED) return "CANCELLED";
    if (s == AUCTION_FLAGGED) return "FLAGGED";
    return "ACTIVE";
}

struct User {
    int id;
    string username, password, fullName;
    UserRole role;
    UserStatus status;
    bool verified;
    User() { id = -1; role = ROLE_BIDDER; status = USER_ACTIVE; verified = false; }
};

struct CategoryInfo {
    int id, parentId;
    string name;
    CategoryInfo() { id = -1; parentId = -1; }
};

struct AuctionItem {
    int id, categoryId, sellerId, leaderId, bidCount;
    string title, categoryName, sellerName, leaderName;
    double basePrice, highestBid;
    long long closingTime;
    AuctionStatus status;
    AuctionItem() {
        id = -1; categoryId = -1; sellerId = -1; leaderId = -1; bidCount = 0;
        leaderName = "None"; basePrice = 0; highestBid = 0; closingTime = 0;
        status = AUCTION_ACTIVE;
    }
};

struct Bid {
    int id, itemId, bidderId;
    string bidderName;
    double amount;
    long long timestamp;
    bool retracted;
    Bid() { id = -1; itemId = -1; bidderId = -1; amount = 0; timestamp = 0; retracted = false; }
};

struct Notification {
    int id, userId;
    string message;
    bool isRead;
    Notification() { id = -1; userId = -1; isRead = false; }
};

struct AuditEntry {
    int id, itemId;
    string username, action;
    double amount;
    AuditEntry() { id = -1; itemId = -1; amount = 0; }
};

#endif
