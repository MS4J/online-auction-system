#ifndef NOTIFICATION_QUEUE_H
#define NOTIFICATION_QUEUE_H

#include "Models.h"
#include <string>

struct AlertQueueNode {
    Notification data;
    AlertQueueNode* next;

    explicit AlertQueueNode(const Notification& notif)
        : data(notif), next(nullptr) {}
};

struct WatchlistNode {
    int userId;
    int itemId;
    WatchlistNode* next;

    WatchlistNode(int uId, int iId)
        : userId(uId), itemId(iId), next(nullptr) {}
};

struct FeaturedTickerNode {
    int itemId;
    std::string title;
    double currentPrice;
    FeaturedTickerNode* next;

    FeaturedTickerNode(int id, const std::string& itemTitle, double price)
        : itemId(id), title(itemTitle), currentPrice(price), next(nullptr) {}
};

// Circular array queue for auctions waiting to close.
class ClosingArrayQueue {
private:
    int* itemIds_;
    int frontIndex_;
    int rearIndex_;
    int count_;
    int capacity_;

    void resize(int newCapacity);

public:
    explicit ClosingArrayQueue(int initialCapacity = 32);
    ~ClosingArrayQueue();

    ClosingArrayQueue(const ClosingArrayQueue&) = delete;
    ClosingArrayQueue& operator=(const ClosingArrayQueue&) = delete;

    bool enqueue(int itemId);
    bool dequeue(int& outItemId);
    bool peek(int& outItemId) const;
    bool contains(int itemId) const;

    bool isEmpty() const;
    int size() const;
    void clear();
};

// Linked-list queue for delivering user alerts in order.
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

    void enqueue(const Notification& notif);
    bool dequeue(Notification& outNotif);
    bool peek(Notification& outNotif) const;

    bool isEmpty() const;
    int size() const;
    void clear();
};

// Singly linked list tracking which users are watching which items.
class WatchlistSinglyList {
private:
    WatchlistNode* head_;
    int count_;

public:
    WatchlistSinglyList();
    ~WatchlistSinglyList();

    WatchlistSinglyList(const WatchlistSinglyList&) = delete;
    WatchlistSinglyList& operator=(const WatchlistSinglyList&) = delete;

    bool add(int userId, int itemId);
    bool remove(int userId, int itemId);
    int removeAllForItem(int itemId);
    bool contains(int userId, int itemId) const;

    int getItemsForUser(int userId, int*& outItemIds) const;
    int getWatchersForItem(int itemId, int*& outUserIds) const;

    int size() const;
    void clear();
};

// Circular linked list for rotating featured items.
class FeaturedCircularList {
private:
    FeaturedTickerNode* tail_; // tail_->next points to the head node.
    FeaturedTickerNode* cursor_;
    int count_;

public:
    FeaturedCircularList();
    ~FeaturedCircularList();

    FeaturedCircularList(const FeaturedCircularList&) = delete;
    FeaturedCircularList& operator=(const FeaturedCircularList&) = delete;

    void upsertFeatured(int itemId, const std::string& title, double currentPrice);
    bool removeFeatured(int itemId);
    bool getNextBanner(int& outItemId, std::string& outBanner);
    int getRotatingSnapshot(int maxItems, std::string*& outBanners) const;

    bool isEmpty() const;
    int size() const;
    void clear();
};

class NotificationQueue {
private:
    ClosingArrayQueue closingQueue_;
    AlertLinkedListQueue pendingAlerts_;
    WatchlistSinglyList watchlist_;
    FeaturedCircularList featuredTicker_;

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

    bool enqueueClosingAuction(int itemId);
    bool dequeueClosingAuction(int& outItemId);
    bool hasPendingClosings() const;
    int getPendingClosingCount() const;

    int enqueueNotification(int recipientUserId,
                            int relatedItemId,
                            NotificationType type,
                            const std::string& message);

    int dispatchPendingNotifications();

    // Array-returning methods allocate output arrays that the caller must delete[].
    int getUnreadForUser(int userId,
                         Notification*& outNotifications,
                         bool markAsRead = true);

    int getAllForUser(int userId, Notification*& outNotifications) const;
    int getUnreadCountForUser(int userId) const;

    bool addToWatchlist(int userId, int itemId);
    bool removeFromWatchlist(int userId, int itemId);
    int clearWatchersForItem(int itemId);
    int getWatchlistItems(int userId, int*& outItemIds) const;
    int getWatchersForItem(int itemId, int*& outUserIds) const;

    void upsertFeaturedItem(int itemId, const std::string& title, double currentPrice);
    bool removeFeaturedItem(int itemId);
    bool nextFeaturedBanner(int& outItemId, std::string& outBanner);
    int getFeaturedSnapshot(int maxItems, std::string*& outBanners) const;

    void loadSavedNotification(const Notification& notif);
    int exportAllNotifications(Notification*& outNotifications) const;
};

#endif
