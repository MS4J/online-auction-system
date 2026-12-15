#ifndef MODELS_H
#define MODELS_H

// ============================================================================
// File: include/Models.h
// Project: Online Auction Management System (CS-222 DSA Semester Project)
// Description: Shared plain data structures (structs), strongly-typed enums,
//              and lightweight inline utility helpers shared across all system
//              modules of the Online Auction Management System.
//
// NOTE: Intentionally includes ONLY <string> and <ctime> — zero STL container
//       or algorithm headers (<vector>, <list>, <map>, <stack>, <queue>, etc.)
//       so all core DSA structures are built from scratch in each module.
// ============================================================================

#include <ctime>
#include <string>

// ============================================================================
// 1. Strongly-Typed Enums (C++11/17 enum class)
// ============================================================================

// Defines the 3 user roles and their privilege levels (Requirements Section 2)
enum class UserRole {
    BIDDER = 0, // Buyer: browse, search, sort, bid, retract bid, receive alerts
    SELLER = 1, // Auctioneer: create/update/cancel listings, monitor/close auctions
    ADMIN  = 2  // System Manager: verify/suspend/delete users, moderate, audit, reports
};

// Tracks whether a user account is allowed to log in (Admin Req 3.2)
enum class UserStatus {
    ACTIVE    = 0,
    SUSPENDED = 1
};

// Lifecycle states of an auction listing (Seller Req 2.2, 2.4 & Admin Req 3.3)
enum class AuctionStatus {
    ACTIVE    = 0, // Currently open and accepting bids
    CLOSED    = 1, // Finalized or expired; winner determined (if bids > 0)
    CANCELLED = 2, // Cancelled by Seller before completion
    FLAGGED   = 3  // Flagged/invalid listing pending Admin review/removal
};

// Categories of FIFO alerts dispatched via NotificationQueue (Feature 6 & Req 1.7)
enum class NotificationType {
    INFO            = 0,
    OUTBID          = 1, // Sent to previous highest bidder when outbid
    AUCTION_WON     = 2, // Sent to winning bidder when auction closes
    AUCTION_SOLD    = 3, // Sent to seller when item sells
    AUCTION_EXPIRED = 4, // Sent to seller if auction closes with 0 bids
    SYSTEM_ALERT    = 5  // Admin moderation, flag, or dispute updates
};

// ============================================================================
// 2. Inline Utility Helpers (Time, File Sanitization & Enum Conversions)
//    All free functions in a header MUST be marked `inline` to satisfy the
//    C++ One Definition Rule (ODR) when included by multiple .cpp files.
// ============================================================================

// Returns current system time as Unix epoch seconds.
// Time Complexity: O(1)
inline long long getCurrentTimestamp() {
    return static_cast<long long>(std::time(nullptr));
}

// Formats a Unix epoch timestamp into "YYYY-MM-DD HH:MM:SS" for UI & reports.
// Time Complexity: O(1)
inline std::string formatTimestamp(long long ts) {
    if (ts <= 0) {
        return "N/A";
    }
    std::time_t rawTime = static_cast<std::time_t>(ts);
    const std::tm* localTm = std::localtime(&rawTime);
    if (localTm == nullptr) {
        return "N/A";
    }
    char buffer[32];
    if (std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", localTm) == 0) {
        return "N/A";
    }
    return std::string(buffer);
}

// Sanitizes user-supplied strings before saving to pipe-delimited ('|') files
// in data/*.txt so delimiters or newlines can never corrupt file records.
// Time Complexity: O(L), where L is input.length()
inline std::string sanitizeField(const std::string& input) {
    std::string cleaned = input;
    for (std::size_t i = 0; i < cleaned.length(); ++i) {
        if (cleaned[i] == '|') {
            cleaned[i] = '/';
        } else if (cleaned[i] == '\n' || cleaned[i] == '\r') {
            cleaned[i] = ' ';
        }
    }
    return cleaned;
}

// --- UserRole <-> std::string ---
inline std::string roleToString(UserRole role) {
    switch (role) {
        case UserRole::BIDDER: return "BIDDER";
        case UserRole::SELLER: return "SELLER";
        case UserRole::ADMIN:  return "ADMIN";
    }
    return "BIDDER";
}

inline UserRole stringToRole(const std::string& str) {
    if (str == "SELLER" || str == "1") return UserRole::SELLER;
    if (str == "ADMIN"  || str == "2") return UserRole::ADMIN;
    return UserRole::BIDDER;
}

// --- UserStatus <-> std::string ---
inline std::string userStatusToString(UserStatus status) {
    switch (status) {
        case UserStatus::ACTIVE:    return "ACTIVE";
        case UserStatus::SUSPENDED: return "SUSPENDED";
    }
    return "ACTIVE";
}

inline UserStatus stringToUserStatus(const std::string& str) {
    if (str == "SUSPENDED" || str == "1") return UserStatus::SUSPENDED;
    return UserStatus::ACTIVE;
}

// --- AuctionStatus <-> std::string ---
inline std::string auctionStatusToString(AuctionStatus status) {
    switch (status) {
        case AuctionStatus::ACTIVE:    return "ACTIVE";
        case AuctionStatus::CLOSED:    return "CLOSED";
        case AuctionStatus::CANCELLED: return "CANCELLED";
        case AuctionStatus::FLAGGED:   return "FLAGGED";
    }
    return "ACTIVE";
}

inline AuctionStatus stringToAuctionStatus(const std::string& str) {
    if (str == "CLOSED"    || str == "1") return AuctionStatus::CLOSED;
    if (str == "CANCELLED" || str == "2") return AuctionStatus::CANCELLED;
    if (str == "FLAGGED"   || str == "3") return AuctionStatus::FLAGGED;
    return AuctionStatus::ACTIVE;
}

// --- NotificationType <-> std::string ---
inline std::string notificationTypeToString(NotificationType type) {
    switch (type) {
        case NotificationType::INFO:            return "INFO";
        case NotificationType::OUTBID:          return "OUTBID";
        case NotificationType::AUCTION_WON:     return "AUCTION_WON";
        case NotificationType::AUCTION_SOLD:    return "AUCTION_SOLD";
        case NotificationType::AUCTION_EXPIRED: return "AUCTION_EXPIRED";
        case NotificationType::SYSTEM_ALERT:    return "SYSTEM_ALERT";
    }
    return "INFO";
}

inline NotificationType stringToNotificationType(const std::string& str) {
    if (str == "OUTBID"          || str == "1") return NotificationType::OUTBID;
    if (str == "AUCTION_WON"     || str == "2") return NotificationType::AUCTION_WON;
    if (str == "AUCTION_SOLD"    || str == "3") return NotificationType::AUCTION_SOLD;
    if (str == "AUCTION_EXPIRED" || str == "4") return NotificationType::AUCTION_EXPIRED;
    if (str == "SYSTEM_ALERT"    || str == "5") return NotificationType::SYSTEM_ALERT;
    return NotificationType::INFO;
}

// ============================================================================
// 3. Core Shared Data Models (Plain Structs)
// ============================================================================

// ----------------------------------------------------------------------------
// User
// Supports:
//   - Feature 1: User Registration, Login & Role Management (UserManager Hash Map)
//   - Bidder Req 1.1 & 1.2: Registration, login, and password recovery
//   - Seller Req 2.1: Seller login/dashboard
//   - Admin Req 3.1 & 3.2: Admin login, view/verify/suspend/delete users
//   - Feature 7: Seller trustScore computed via TrustGraph (BFS/DFS)
// ----------------------------------------------------------------------------
struct User {
    int userId;
    std::string username;
    std::string password;
    std::string fullName;
    std::string email;
    std::string securityQuestion;
    std::string securityAnswer;
    UserRole role;
    UserStatus status;
    bool isVerified;
    double trustScore;

    User()
        : userId(-1),
          username(""),
          password(""),
          fullName(""),
          email(""),
          securityQuestion(""),
          securityAnswer(""),
          role(UserRole::BIDDER),
          status(UserStatus::ACTIVE),
          isVerified(false),
          trustScore(100.0) {}

    User(int id,
         const std::string& uname,
         const std::string& pwd,
         const std::string& name,
         const std::string& mail,
         const std::string& secQ,
         const std::string& secA,
         UserRole userRole,
         UserStatus userStatus = UserStatus::ACTIVE,
         bool verified = false,
         double trust = 100.0)
        : userId(id),
          username(uname),
          password(pwd),
          fullName(name),
          email(mail),
          securityQuestion(secQ),
          securityAnswer(secA),
          role(userRole),
          status(userStatus),
          isVerified(verified),
          trustScore(trust) {}
};

// ----------------------------------------------------------------------------
// CategoryInfo
// Supports:
//   - Feature 2: Auction Item Listing & Category Hierarchy (CategoryTree)
//   - Feature 8: Saving/loading category metadata in data/categories.txt
// NOTE: CategoryTree defines its own CategoryNode class with firstChild /
//       nextSibling pointers to satisfy the "Classes with Nodes" requirement.
// ----------------------------------------------------------------------------
struct CategoryInfo {
    int categoryId;
    int parentCategoryId; // -1 or 0 for top-level/root categories
    std::string name;
    std::string description;

    CategoryInfo()
        : categoryId(-1),
          parentCategoryId(-1),
          name(""),
          description("") {}

    CategoryInfo(int id,
                 int parentId,
                 const std::string& catName,
                 const std::string& catDesc = "")
        : categoryId(id),
          parentCategoryId(parentId),
          name(catName),
          description(catDesc) {}
};

// ----------------------------------------------------------------------------
// AuctionItem
// Supports:
//   - Feature 2 & 5: Listing, Search, Price/Category Filter & Sorting (ItemCatalog)
//   - Feature 3: Live Highest Bid & Leading Bidder Tracking (BiddingEngine)
//   - Feature 6: Expiration check, Automated Closing & Featured Ticker (Circular LL)
//   - Admin Req 3.3: Flagging, approving, or removing listings
// ----------------------------------------------------------------------------
struct AuctionItem {
    int itemId;
    std::string title;
    std::string description;
    int categoryId;
    std::string categoryName;
    int sellerId;
    std::string sellerUsername;
    double basePrice;
    double currentHighestBid;
    int leadingBidderId;
    std::string leadingBidderUsername;
    int bidCount;
    long long createdAt;
    long long closingTime;
    AuctionStatus status;
    bool isFeatured;

    AuctionItem()
        : itemId(-1),
          title(""),
          description(""),
          categoryId(-1),
          categoryName(""),
          sellerId(-1),
          sellerUsername(""),
          basePrice(0.0),
          currentHighestBid(0.0),
          leadingBidderId(-1),
          leadingBidderUsername("None"),
          bidCount(0),
          createdAt(0),
          closingTime(0),
          status(AuctionStatus::ACTIVE),
          isFeatured(false) {}

    AuctionItem(int id,
                const std::string& itemTitle,
                const std::string& itemDesc,
                int catId,
                const std::string& catName,
                int sId,
                const std::string& sName,
                double startPrice,
                long long createdTs,
                long long closeTs,
                AuctionStatus itemStatus = AuctionStatus::ACTIVE,
                bool featured = false)
        : itemId(id),
          title(itemTitle),
          description(itemDesc),
          categoryId(catId),
          categoryName(catName),
          sellerId(sId),
          sellerUsername(sName),
          basePrice(startPrice),
          currentHighestBid(0.0),
          leadingBidderId(-1),
          leadingBidderUsername("None"),
          bidCount(0),
          createdAt(createdTs),
          closingTime(closeTs),
          status(itemStatus),
          isFeatured(featured) {}

    // Returns the baseline price a new bid must beat.
    // If no bids exist yet, the bid must at least meet/exceed basePrice;
    // otherwise it must exceed currentHighestBid.
    // Time Complexity: O(1)
    double getMinimumNextBid() const {
        if (bidCount == 0 || currentHighestBid < basePrice) {
            return basePrice;
        }
        return currentHighestBid;
    }

    // Returns remaining seconds before closingTime (0 if already expired).
    // Time Complexity: O(1)
    long long getRemainingSeconds(long long now = getCurrentTimestamp()) const {
        return (closingTime > now) ? (closingTime - now) : 0;
    }

    // Returns true if closingTime is set and current time has reached/passed it.
    // Time Complexity: O(1)
    bool isExpired(long long now = getCurrentTimestamp()) const {
        return (closingTime > 0 && now >= closingTime);
    }
};

// ----------------------------------------------------------------------------
// Bid
// Supports:
//   - Feature 3: Max-Heap / Priority Queue for real-time highest bid (BiddingEngine)
//   - Feature 4: Doubly Linked List bid history & ArrayStack undo/retract (BidHistory)
//   - Bidder Req 1.4, 1.5, 1.6: Place bid, view history, retract recent bid
// ----------------------------------------------------------------------------
struct Bid {
    int bidId;
    int itemId;
    int bidderId;
    std::string bidderUsername;
    double amount;
    long long timestamp;
    bool isRetracted;

    Bid()
        : bidId(-1),
          itemId(-1),
          bidderId(-1),
          bidderUsername(""),
          amount(0.0),
          timestamp(0),
          isRetracted(false) {}

    Bid(int bId,
        int iId,
        int uId,
        const std::string& uName,
        double bidAmount,
        long long ts,
        bool retracted = false)
        : bidId(bId),
          itemId(iId),
          bidderId(uId),
          bidderUsername(uName),
          amount(bidAmount),
          timestamp(ts),
          isRetracted(retracted) {}
};

// ----------------------------------------------------------------------------
// Transaction
// Supports:
//   - Seller Req 2.4: Finalize auction & view completed transaction records
//   - Admin Req 3.4: Dispute resolution (isDisputed & disputeNote)
//   - Feature 6: Winner determination record when auction closes
//   - Feature 7: Buyer-Seller interaction edges in TrustGraph
//   - Feature 8: Saved/loaded in data/transactions.txt & used for Admin reports
// ----------------------------------------------------------------------------
struct Transaction {
    int transactionId;
    int itemId;
    std::string itemTitle;
    int sellerId;
    std::string sellerUsername;
    int buyerId;
    std::string buyerUsername;
    double finalPrice;
    long long timestamp;
    bool isDisputed;
    std::string disputeNote;

    Transaction()
        : transactionId(-1),
          itemId(-1),
          itemTitle(""),
          sellerId(-1),
          sellerUsername(""),
          buyerId(-1),
          buyerUsername(""),
          finalPrice(0.0),
          timestamp(0),
          isDisputed(false),
          disputeNote("") {}

    Transaction(int txId,
                int iId,
                const std::string& iTitle,
                int sId,
                const std::string& sName,
                int bId,
                const std::string& bName,
                double price,
                long long ts,
                bool disputed = false,
                const std::string& note = "")
        : transactionId(txId),
          itemId(iId),
          itemTitle(iTitle),
          sellerId(sId),
          sellerUsername(sName),
          buyerId(bId),
          buyerUsername(bName),
          finalPrice(price),
          timestamp(ts),
          isDisputed(disputed),
          disputeNote(note) {}
};

// ----------------------------------------------------------------------------
// Notification
// Supports:
//   - Bidder Req 1.7: Receive win/outbid notifications
//   - Feature 6: FIFO alert dispatching via LinkedListQueue (NotificationQueue)
// ----------------------------------------------------------------------------
struct Notification {
    int notificationId;
    int recipientUserId;
    int relatedItemId;
    NotificationType type;
    std::string message;
    long long timestamp;
    bool isRead;

    Notification()
        : notificationId(-1),
          recipientUserId(-1),
          relatedItemId(-1),
          type(NotificationType::INFO),
          message(""),
          timestamp(0),
          isRead(false) {}

    Notification(int nId,
                 int recipientId,
                 int itemId,
                 NotificationType notifType,
                 const std::string& msg,
                 long long ts,
                 bool read = false)
        : notificationId(nId),
          recipientUserId(recipientId),
          relatedItemId(itemId),
          type(notifType),
          message(msg),
          timestamp(ts),
          isRead(read) {}
};

// ----------------------------------------------------------------------------
// AuditLogEntry
// Supports:
//   - Feature 4: Bid audit trail stored in LinkedListStack (BidHistory)
//   - Admin Req 3.4: Inspect bid audit logs and resolve disputes
// ----------------------------------------------------------------------------
struct AuditLogEntry {
    int logId;
    int bidId;
    int itemId;
    int userId;
    std::string username;
    std::string action;  // e.g., "BID_PLACED", "BID_RETRACTED", "DISPUTE_RESOLVED"
    double amount;
    long long timestamp;
    std::string details;

    AuditLogEntry()
        : logId(-1),
          bidId(-1),
          itemId(-1),
          userId(-1),
          username(""),
          action(""),
          amount(0.0),
          timestamp(0),
          details("") {}

    AuditLogEntry(int id,
                  int bId,
                  int iId,
                  int uId,
                  const std::string& uname,
                  const std::string& act,
                  double amt,
                  long long ts,
                  const std::string& desc = "")
        : logId(id),
          bidId(bId),
          itemId(iId),
          userId(uId),
          username(uname),
          action(act),
          amount(amt),
          timestamp(ts),
          details(desc) {}
};

#endif // MODELS_H
