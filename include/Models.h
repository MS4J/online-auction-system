#ifndef MODELS_H
#define MODELS_H

#include <cctype>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>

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
    std::system("cls");
#else
    std::system("clear");
#endif
}

inline long long getCurrentTimestamp() {
    return static_cast<long long>(std::time(nullptr));
}

inline std::string formatTimestamp(long long ts) {
    if (ts <= 0) return "N/A";
    std::time_t raw = static_cast<std::time_t>(ts);
    const std::tm* localTm = std::localtime(&raw);
    if (!localTm) return "N/A";
    char buf[32];
    if (std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localTm) == 0) return "N/A";
    return std::string(buf);
}

inline std::string trimText(const std::string& text) {
    std::size_t start = 0;
    while (start < text.length() && std::isspace((unsigned char)text[start])) start++;
    std::size_t end = text.length();
    while (end > start && std::isspace((unsigned char)text[end - 1])) end--;
    return text.substr(start, end - start);
}

inline std::string toLowerText(const std::string& text) {
    std::string out = trimText(text);
    for (std::size_t i = 0; i < out.length(); i++) {
        out[i] = (char)std::tolower((unsigned char)out[i]);
    }
    return out;
}

inline std::string formatMoney(double value) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << value;
    return oss.str();
}

// Replace '|' and newlines so pipe-delimited text files stay valid.
inline std::string sanitizeField(const std::string& input) {
    std::string cleaned = input;
    for (std::size_t i = 0; i < cleaned.length(); i++) {
        if (cleaned[i] == '|') cleaned[i] = '/';
        else if (cleaned[i] == '\n' || cleaned[i] == '\r') cleaned[i] = ' ';
    }
    return cleaned;
}

inline bool failMsg(std::string* outError, const std::string& msg) {
    if (outError) *outError = msg;
    return false;
}

inline std::string roleToString(UserRole r) {
    if (r == UserRole::SELLER) return "SELLER";
    if (r == UserRole::ADMIN) return "ADMIN";
    return "BIDDER";
}

inline UserRole stringToRole(const std::string& s) {
    if (s == "SELLER" || s == "1") return UserRole::SELLER;
    if (s == "ADMIN" || s == "2") return UserRole::ADMIN;
    return UserRole::BIDDER;
}

inline std::string userStatusToString(UserStatus s) {
    return (s == UserStatus::SUSPENDED) ? "SUSPENDED" : "ACTIVE";
}

inline UserStatus stringToUserStatus(const std::string& s) {
    return (s == "SUSPENDED" || s == "1") ? UserStatus::SUSPENDED : UserStatus::ACTIVE;
}

inline std::string auctionStatusToString(AuctionStatus s) {
    if (s == AuctionStatus::CLOSED) return "CLOSED";
    if (s == AuctionStatus::CANCELLED) return "CANCELLED";
    if (s == AuctionStatus::FLAGGED) return "FLAGGED";
    return "ACTIVE";
}

inline AuctionStatus stringToAuctionStatus(const std::string& s) {
    if (s == "CLOSED" || s == "1") return AuctionStatus::CLOSED;
    if (s == "CANCELLED" || s == "2") return AuctionStatus::CANCELLED;
    if (s == "FLAGGED" || s == "3") return AuctionStatus::FLAGGED;
    return AuctionStatus::ACTIVE;
}

inline std::string notificationTypeToString(NotificationType t) {
    if (t == NotificationType::OUTBID) return "OUTBID";
    if (t == NotificationType::AUCTION_WON) return "AUCTION_WON";
    if (t == NotificationType::AUCTION_SOLD) return "AUCTION_SOLD";
    if (t == NotificationType::AUCTION_EXPIRED) return "AUCTION_EXPIRED";
    if (t == NotificationType::SYSTEM_ALERT) return "SYSTEM_ALERT";
    return "INFO";
}

inline NotificationType stringToNotificationType(const std::string& s) {
    if (s == "OUTBID" || s == "1") return NotificationType::OUTBID;
    if (s == "AUCTION_WON" || s == "2") return NotificationType::AUCTION_WON;
    if (s == "AUCTION_SOLD" || s == "3") return NotificationType::AUCTION_SOLD;
    if (s == "AUCTION_EXPIRED" || s == "4") return NotificationType::AUCTION_EXPIRED;
    if (s == "SYSTEM_ALERT" || s == "5") return NotificationType::SYSTEM_ALERT;
    return NotificationType::INFO;
}

struct User {
    int userId = -1;
    std::string username;
    std::string password;
    std::string fullName;
    std::string email;
    std::string securityQuestion;
    std::string securityAnswer;
    UserRole role = UserRole::BIDDER;
    UserStatus status = UserStatus::ACTIVE;
    bool isVerified = false;
    double trustScore = 100.0;
};

struct CategoryInfo {
    int categoryId = -1;
    int parentCategoryId = -1;
    std::string name;
    std::string description;
};

struct AuctionItem {
    int itemId = -1;
    std::string title;
    std::string description;
    int categoryId = -1;
    std::string categoryName;
    int sellerId = -1;
    std::string sellerUsername;
    double basePrice = 0.0;
    double currentHighestBid = 0.0;
    int leadingBidderId = -1;
    std::string leadingBidderUsername = "None";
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
    std::string bidderUsername;
    double amount = 0.0;
    long long timestamp = 0;
    bool isRetracted = false;
};

struct Transaction {
    int transactionId = -1;
    int itemId = -1;
    std::string itemTitle;
    int sellerId = -1;
    std::string sellerUsername;
    int buyerId = -1;
    std::string buyerUsername;
    double finalPrice = 0.0;
    long long timestamp = 0;
    bool isDisputed = false;
    std::string disputeNote;
};

struct Notification {
    int notificationId = -1;
    int recipientUserId = -1;
    int relatedItemId = -1;
    NotificationType type = NotificationType::INFO;
    std::string message;
    long long timestamp = 0;
    bool isRead = false;
};

struct AuditLogEntry {
    int logId = -1;
    int bidId = -1;
    int itemId = -1;
    int userId = -1;
    std::string username;
    std::string action;
    double amount = 0.0;
    long long timestamp = 0;
    std::string details;
};

#endif
