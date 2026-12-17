#ifndef MODELS_CPP
#define MODELS_CPP

#include <cctype>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

using namespace std;

enum class UserRole { BIDDER = 0, SELLER = 1, ADMIN = 2 };
enum class UserStatus { ACTIVE = 0, SUSPENDED = 1 };
enum class AuctionStatus { ACTIVE = 0, CLOSED = 1, CANCELLED = 2, FLAGGED = 3 };
enum class NotificationType {
    INFO = 0,
    OUTBID = 1,
    AUCTION_WON = 2,
    AUCTION_SOLD = 3,
    AUCTION_EXPIRED = 4,
    SYSTEM_ALERT = 5
};

inline void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

inline long long getCurrentTimestamp() {
    return static_cast<long long>(time(nullptr));
}

inline string formatTimestamp(long long ts) {
    if (ts <= 0) return "N/A";
    time_t raw = static_cast<time_t>(ts);
    const tm* localTm = localtime(&raw);
    if (!localTm) return "N/A";
    char buf[32];
    if (strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localTm) == 0) return "N/A";
    return string(buf);
}

inline string trimText(const string& text) {
    size_t start = 0;
    while (start < text.length() && isspace((unsigned char)text[start])) start++;
    size_t end = text.length();
    while (end > start && isspace((unsigned char)text[end - 1])) end--;
    return text.substr(start, end - start);
}

inline string toLowerText(const string& text) {
    string out = trimText(text);
    for (size_t i = 0; i < out.length(); i++) {
        out[i] = (char)tolower((unsigned char)out[i]);
    }
    return out;
}

inline string formatMoney(double value) {
    ostringstream oss;
    oss << fixed << setprecision(2) << value;
    return oss.str();
}

// Replace '|' and newlines so pipe-delimited text files stay valid.
inline string sanitizeField(const string& input) {
    string cleaned = input;
    for (size_t i = 0; i < cleaned.length(); i++) {
        if (cleaned[i] == '|') cleaned[i] = '/';
        else if (cleaned[i] == '\n' || cleaned[i] == '\r') cleaned[i] = ' ';
    }
    return cleaned;
}

inline bool failMsg(string* outError, const string& msg) {
    if (outError) *outError = msg;
    return false;
}

// Shared helper to double dynamic array capacity without STL containers.
template <typename T>
inline void growArray(T*& arr, int count, int& capacity) {
    int newCap = (capacity > 0) ? (capacity * 2) : 16;
    T* buf = new T[newCap];
    for (int i = 0; i < count; i++) buf[i] = arr[i];
    delete[] arr;
    arr = buf;
    capacity = newCap;
}

inline bool arrayContains(const int* arr, int count, int target) {
    for (int i = 0; i < count; i++) {
        if (arr[i] == target) return true;
    }
    return false;
}

inline string roleToString(UserRole r) {
    if (r == UserRole::SELLER) return "SELLER";
    if (r == UserRole::ADMIN) return "ADMIN";
    return "BIDDER";
}

inline UserRole stringToRole(const string& s) {
    if (s == "SELLER" || s == "1") return UserRole::SELLER;
    if (s == "ADMIN" || s == "2") return UserRole::ADMIN;
    return UserRole::BIDDER;
}

inline string userStatusToString(UserStatus s) {
    return (s == UserStatus::SUSPENDED) ? "SUSPENDED" : "ACTIVE";
}

inline UserStatus stringToUserStatus(const string& s) {
    return (s == "SUSPENDED" || s == "1") ? UserStatus::SUSPENDED : UserStatus::ACTIVE;
}

inline string auctionStatusToString(AuctionStatus s) {
    if (s == AuctionStatus::CLOSED) return "CLOSED";
    if (s == AuctionStatus::CANCELLED) return "CANCELLED";
    if (s == AuctionStatus::FLAGGED) return "FLAGGED";
    return "ACTIVE";
}

inline AuctionStatus stringToAuctionStatus(const string& s) {
    if (s == "CLOSED" || s == "1") return AuctionStatus::CLOSED;
    if (s == "CANCELLED" || s == "2") return AuctionStatus::CANCELLED;
    if (s == "FLAGGED" || s == "3") return AuctionStatus::FLAGGED;
    return AuctionStatus::ACTIVE;
}

inline string notificationTypeToString(NotificationType t) {
    if (t == NotificationType::OUTBID) return "OUTBID";
    if (t == NotificationType::AUCTION_WON) return "AUCTION_WON";
    if (t == NotificationType::AUCTION_SOLD) return "AUCTION_SOLD";
    if (t == NotificationType::AUCTION_EXPIRED) return "AUCTION_EXPIRED";
    if (t == NotificationType::SYSTEM_ALERT) return "SYSTEM_ALERT";
    return "INFO";
}

inline NotificationType stringToNotificationType(const string& s) {
    if (s == "OUTBID" || s == "1") return NotificationType::OUTBID;
    if (s == "AUCTION_WON" || s == "2") return NotificationType::AUCTION_WON;
    if (s == "AUCTION_SOLD" || s == "3") return NotificationType::AUCTION_SOLD;
    if (s == "AUCTION_EXPIRED" || s == "4") return NotificationType::AUCTION_EXPIRED;
    if (s == "SYSTEM_ALERT" || s == "5") return NotificationType::SYSTEM_ALERT;
    return NotificationType::INFO;
}

struct User {
    int userId = -1;
    string username;
    string password;
    string fullName;
    string email;
    string securityQuestion;
    string securityAnswer;
    UserRole role = UserRole::BIDDER;
    UserStatus status = UserStatus::ACTIVE;
    bool isVerified = false;
    double trustScore = 100.0;
};

struct CategoryInfo {
    int categoryId = -1;
    int parentCategoryId = -1;
    string name;
    string description;
};

struct AuctionItem {
    int itemId = -1;
    string title;
    string description;
    int categoryId = -1;
    string categoryName;
    int sellerId = -1;
    string sellerUsername;
    double basePrice = 0.0;
    double currentHighestBid = 0.0;
    int leadingBidderId = -1;
    string leadingBidderUsername = "None";
    int bidCount = 0;
    long long createdAt = 0;
    long long closingTime = 0;
    AuctionStatus status = AuctionStatus::ACTIVE;
    bool isFeatured = false;

    double getEffectivePrice() const {
        return (bidCount > 0 && currentHighestBid >= basePrice) ? currentHighestBid : basePrice;
    }

    long long getRemainingSeconds(long long now = getCurrentTimestamp()) const {
        return (closingTime > now) ? (closingTime - now) : 0;
    }

    bool isExpired(long long now = getCurrentTimestamp()) const {
        return closingTime > 0 && now >= closingTime;
    }
};

struct Bid {
    int bidId = -1;
    int itemId = -1;
    int bidderId = -1;
    string bidderUsername;
    double amount = 0.0;
    long long timestamp = 0;
    bool isRetracted = false;
};

struct Transaction {
    int transactionId = -1;
    int itemId = -1;
    string itemTitle;
    int sellerId = -1;
    string sellerUsername;
    int buyerId = -1;
    string buyerUsername;
    double finalPrice = 0.0;
    long long timestamp = 0;
    bool isDisputed = false;
    string disputeNote;
};

struct Notification {
    int notificationId = -1;
    int recipientUserId = -1;
    int relatedItemId = -1;
    NotificationType type = NotificationType::INFO;
    string message;
    long long timestamp = 0;
    bool isRead = false;
};

struct AuditLogEntry {
    int logId = -1;
    int bidId = -1;
    int itemId = -1;
    int userId = -1;
    string username;
    string action;
    double amount = 0.0;
    long long timestamp = 0;
    string details;
};

#endif
