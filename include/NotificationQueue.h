#ifndef NOTIFICATION_QUEUE_H
#define NOTIFICATION_QUEUE_H

// ============================================================================
// File: include/NotificationQueue.h
// Project: Online Auction Management System (CS-222 DSA Semester Project)
// Feature: Feature 6 — Automated Auction Closing, Winner Determination &
//          Notification Queue
// DSA Concepts:
//   1. Queue using Circular Array (ClosingArrayQueue) for pending/expired
//      auction closing jobs (Breakdown 6.1 & 6.2)
//   2. Queue using Linked List (AlertLinkedListQueue + AlertQueueNode) for
//      FIFO win/outbid/seller/system notifications (Breakdown 6.1 & 6.3)
//   3. Singly Linked List (WatchlistSinglyList + WatchlistNode) for bidder
//      item watchlists & active item tracking
//   4. Circular Linked List (FeaturedCircularList + FeaturedTickerNode) for
//      rotating Featured Auction Ticker banner on the dashboard
//   5. Classes with Nodes (AlertQueueNode, WatchlistNode, FeaturedTickerNode)
// ============================================================================

#include "Models.h"
#include <string>

// Linked List Queue Node for FIFO Notifications
struct AlertQueueNode {
    Notification data;
    AlertQueueNode* next;

    explicit AlertQueueNode(const Notification& notif)
        : data(notif), next(nullptr) {}
};

// Singly Linked List Node tracking a bidder watching an auction item
struct WatchlistNode {
    int userId;
    int itemId;
    WatchlistNode* next;

    WatchlistNode(int uId, int iId)
        : userId(uId), itemId(iId), next(nullptr) {}
};

// Circular Linked List Node for rotating Featured Auctions ticker
struct FeaturedTickerNode {
    int itemId;
    std::string title;
    double currentPrice;
    FeaturedTickerNode* next;

    FeaturedTickerNode(int id, const std::string& itemTitle, double price)
        : itemId(id), title(itemTitle), currentPrice(price), next(nullptr) {}
};

// ----------------------------------------------------------------------------
// 1. Queue Implemented Using Circular Array (Satisfies Array-Based Queue Req)
// Queues itemIds of ending/expired auctions waiting to be finalized in FIFO.
// ----------------------------------------------------------------------------
class ClosingArrayQueue {
private:
    int* itemIds_;   // Circular buffer of auction itemIds
    int frontIndex_;
    int rearIndex_;
    int count_;
    int capacity_;

    // Doubles buffer capacity while unwrapping circular order. Time: O(N)
    void resize(int newCapacity);

public:
    explicit ClosingArrayQueue(int initialCapacity = 32);
    ~ClosingArrayQueue();

    ClosingArrayQueue(const ClosingArrayQueue&) = delete;
    ClosingArrayQueue& operator=(const ClosingArrayQueue&) = delete;

    // Enqueues an auction itemId (prevents duplicate queued IDs). Time: O(N) check / O(1) insert
    bool enqueue(int itemId);

    // Dequeues the front auction itemId in FIFO order. Time Complexity: O(1)
    bool dequeue(int& outItemId);

    // Peeks at the next auction itemId without removing. Time Complexity: O(1)
    bool peek(int& outItemId) const;

    // Checks if itemId is already queued. Time Complexity: O(N)
    bool contains(int itemId) const;

    bool isEmpty() const; // O(1)
    int size() const;     // O(1)
    void clear();         // O(1)
};

// ----------------------------------------------------------------------------
// 2. Queue Implemented Using Linked List (Satisfies Linked-List Queue Req)
// Dispatches win, outbid, seller, and system notifications in strict FIFO order.
// ----------------------------------------------------------------------------
class AlertLinkedListQueue {
private:
    AlertQueueNode* front_;
    AlertQueueNode* rear_;
    int count_;

public:
    AlertLinkedListQueue();
    ~AlertLinkedListQueue();

    AlertLinkedListQueue(const AlertLinkedListQueue&) = delete;
    AlertLinkedListQueue& operator=(const AlertLinkedListQueue&) = delete;

    // Enqueues notification at rear_ in O(1) time.
    void enqueue(const Notification& notif);

    // Dequeues oldest notification from front_ in O(1) time.
    bool dequeue(Notification& outNotif);

    // Peeks at front_ notification without removing. Time: O(1)
    bool peek(Notification& outNotif) const;

    bool isEmpty() const; // O(1)
    int size() const;     // O(1)
    void clear();         // O(N)
};

// ----------------------------------------------------------------------------
// 3. Singly Linked List (Satisfies Singly Linked List Req)
// Tracks bidder watchlists (which users are following which items).
// ----------------------------------------------------------------------------
class WatchlistSinglyList {
private:
    WatchlistNode* head_;
    int count_;

public:
    WatchlistSinglyList();
    ~WatchlistSinglyList();

    WatchlistSinglyList(const WatchlistSinglyList&) = delete;
    WatchlistSinglyList& operator=(const WatchlistSinglyList&) = delete;

    // Adds (userId, itemId) if not already watched. Time Complexity: O(N)
    bool add(int userId, int itemId);

    // Removes (userId, itemId) from singly linked list. Time Complexity: O(N)
    bool remove(int userId, int itemId);

    // Removes all watchlist entries for a closed/removed item. Time: O(N)
    int removeAllForItem(int itemId);

    // Checks if userId is watching itemId. Time Complexity: O(N)
    bool contains(int userId, int itemId) const;

    // Allocates `outItemIds` with all items watched by userId (caller `delete[]`s). Time: O(N)
    int getItemsForUser(int userId, int*& outItemIds) const;

    // Allocates `outUserIds` with all users watching itemId (caller `delete[]`s). Time: O(N)
    int getWatchersForItem(int itemId, int*& outUserIds) const;

    int size() const; // O(1)
    void clear();     // O(N)
};

// ----------------------------------------------------------------------------
// 4. Circular Linked List (Satisfies Circular Linked List Req)
// Rotates featured active auctions endlessly across dashboard views.
// ----------------------------------------------------------------------------
class FeaturedCircularList {
private:
    FeaturedTickerNode* tail_;   // tail_->next is head (circular invariant)
    FeaturedTickerNode* cursor_; // Tracks current position in rotation
    int count_;

public:
    FeaturedCircularList();
    ~FeaturedCircularList();

    FeaturedCircularList(const FeaturedCircularList&) = delete;
    FeaturedCircularList& operator=(const FeaturedCircularList&) = delete;

    // Inserts or updates a featured auction node in the circular list. Time: O(N)
    void upsertFeatured(int itemId, const std::string& title, double currentPrice);

    // Removes an item from the circular ticker (e.g., when auction closes). Time: O(N)
    bool removeFeatured(int itemId);

    // Advances cursor_ cyclically and returns formatted ticker banner. Time: O(1)
    bool getNextBanner(int& outItemId, std::string& outBanner);

    // Exports up to `maxItems` banners starting from cursor_ (caller `delete[]`s). Time: O(K)
    int getRotatingSnapshot(int maxItems, std::string*& outBanners) const;

    bool isEmpty() const; // O(1)
    int size() const;     // O(1)
    void clear();         // O(N)
};

// ----------------------------------------------------------------------------
// Unified NotificationQueue Coordinator
// Exposes ClosingArrayQueue, AlertLinkedListQueue (+ persisted user inbox),
// WatchlistSinglyList, and FeaturedCircularList cleanly to AuctionApp.
// ----------------------------------------------------------------------------
class NotificationQueue {
private:
    ClosingArrayQueue closingQueue_;       // Array-based Queue (closing jobs)
    AlertLinkedListQueue pendingAlerts_;   // Linked-List Queue (FIFO dispatch)
    WatchlistSinglyList watchlist_;        // Singly Linked List (watchlists)
    FeaturedCircularList featuredTicker_;  // Circular Linked List (featured banner)

    // Dynamic array storing dispatched notifications for user inbox & FileStorage
    Notification* dispatchedInbox_;
    int inboxCount_;
    int inboxCapacity_;
    int nextNotificationId_;

    void resizeInbox(int newCapacity);
    void appendToInbox(const Notification& notif);

public:
    NotificationQueue();
    ~NotificationQueue();

    NotificationQueue(const NotificationQueue&) = delete;
    NotificationQueue& operator=(const NotificationQueue&) = delete;

    void clear();

    // --- Automated Auction Closing Queue (Array Queue) ---
    bool enqueueClosingAuction(int itemId);
    bool dequeueClosingAuction(int& outItemId);
    bool hasPendingClosings() const;
    int getPendingClosingCount() const;

    // --- FIFO Notifications (Linked-List Queue + User Inbox) ---

    // Enqueues a new alert onto AlertLinkedListQueue in O(1) time.
    int enqueueNotification(int recipientUserId,
                            int relatedItemId,
                            NotificationType type,
                            const std::string& message);

    // Dequeues all pending alerts in FIFO order and delivers them to inbox.
    // Returns count dispatched. Time Complexity: O(K)
    int dispatchPendingNotifications();

    // Returns unread notifications for userId (optionally marking them read).
    // Caller must `delete[] outNotifications`. Time Complexity: O(N)
    int getUnreadForUser(int userId,
                         Notification*& outNotifications,
                         bool markAsRead = true);

    // Returns full notification history for userId. Caller `delete[]`s. Time: O(N)
    int getAllForUser(int userId, Notification*& outNotifications) const;

    // Counts unread alerts for badge display in Bidder/Seller/Admin menus. Time: O(N)
    int getUnreadCountForUser(int userId) const;

    // --- Watchlist (Singly Linked List) ---
    bool addToWatchlist(int userId, int itemId);
    bool removeFromWatchlist(int userId, int itemId);
    int clearWatchersForItem(int itemId);
    int getWatchlistItems(int userId, int*& outItemIds) const;
    int getWatchersForItem(int itemId, int*& outUserIds) const;

    // --- Featured Ticker (Circular Linked List) ---
    void upsertFeaturedItem(int itemId, const std::string& title, double currentPrice);
    bool removeFeaturedItem(int itemId);
    bool nextFeaturedBanner(int& outItemId, std::string& outBanner);
    int getFeaturedSnapshot(int maxItems, std::string*& outBanners) const;

    // --- FileStorage Persistence Helpers ---
    void loadSavedNotification(const Notification& notif);
    int exportAllNotifications(Notification*& outNotifications) const;
};

#endif // NOTIFICATION_QUEUE_H
