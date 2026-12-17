#ifndef NOTIFICATION_QUEUE_H
#define NOTIFICATION_QUEUE_H

#include "Models.h"
#include <string>

struct AlertQueueNode {
    Notification data;
    AlertQueueNode* next;

    AlertQueueNode(const Notification& n) : data(n), next(nullptr) {}
};

struct WatchlistNode {
    int userId;
    int itemId;
    WatchlistNode* next;

    WatchlistNode(int uId, int iId) : userId(uId), itemId(iId), next(nullptr) {}
};

struct FeaturedTickerNode {
    int itemId;
    std::string title;
    double currentPrice;
    FeaturedTickerNode* next;

    FeaturedTickerNode(int id, const std::string& t, double p)
        : itemId(id), title(t), currentPrice(p), next(nullptr) {}
};

// Circular Array Queue: holds expired item IDs waiting to be closed.
class ClosingArrayQueue {
private:
    int* itemIds_;
    int frontIndex_;
    int rearIndex_;
    int count_;
    int capacity_;

    void resize(int newCapacity);
    bool contains(int itemId) const;

public:
    ClosingArrayQueue();
    ~ClosingArrayQueue();

    bool enqueue(int itemId);
    bool dequeue(int& outItemId);
    void clear() { frontIndex_ = rearIndex_ = count_ = 0; }
};

// Linked-List Queue: FIFO alert delivery.
class AlertLinkedListQueue {
private:
    AlertQueueNode* front_;
    AlertQueueNode* rear_;

public:
    AlertLinkedListQueue() : front_(nullptr), rear_(nullptr) {}
    ~AlertLinkedListQueue() { clear(); }

    void enqueue(const Notification& notif);
    bool dequeue(Notification& outNotif);
    void clear();
};

// Singly Linked List: maps users to watched items.
class WatchlistSinglyList {
private:
    WatchlistNode* head_;
    int count_;

public:
    WatchlistSinglyList() : head_(nullptr), count_(0) {}
    ~WatchlistSinglyList() { clear(); }

    bool add(int userId, int itemId);
    bool remove(int userId, int itemId);
    int removeAllForItem(int itemId);
    int getItemsForUser(int userId, int*& outItemIds) const;
    int getWatchersForItem(int itemId, int*& outUserIds) const;
    void clear();
};

// Circular Linked List: rotates featured auction banners.
class FeaturedCircularList {
private:
    FeaturedTickerNode* tail_; // tail_->next points to head
    FeaturedTickerNode* cursor_;
    int count_;

public:
    FeaturedCircularList() : tail_(nullptr), cursor_(nullptr), count_(0) {}
    ~FeaturedCircularList() { clear(); }

    void upsertFeatured(int itemId, const std::string& title, double currentPrice);
    bool removeFeatured(int itemId);
    bool getNextBanner(int& outItemId, std::string& outBanner);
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

    void appendToInbox(const Notification& notif);

public:
    NotificationQueue();
    ~NotificationQueue();

    void clear();

    bool enqueueClosingAuction(int itemId) { return closingQueue_.enqueue(itemId); }
    bool dequeueClosingAuction(int& outItemId) { return closingQueue_.dequeue(outItemId); }

    int enqueueNotification(int recipientUserId, int relatedItemId, NotificationType type, const std::string& message);
    int dispatchPendingNotifications();
    int getUnreadForUser(int userId, Notification*& outNotifications, bool markAsRead = true);
    int getAllForUser(int userId, Notification*& outNotifications) const;
    int getUnreadCountForUser(int userId) const;

    bool addToWatchlist(int userId, int itemId) { return watchlist_.add(userId, itemId); }
    bool removeFromWatchlist(int userId, int itemId) { return watchlist_.remove(userId, itemId); }
    int clearWatchersForItem(int itemId) { return watchlist_.removeAllForItem(itemId); }
    int getWatchlistItems(int userId, int*& outItemIds) const { return watchlist_.getItemsForUser(userId, outItemIds); }
    int getWatchersForItem(int itemId, int*& outUserIds) const { return watchlist_.getWatchersForItem(itemId, outUserIds); }

    void upsertFeaturedItem(int itemId, const std::string& title, double price) { featuredTicker_.upsertFeatured(itemId, title, price); }
    bool removeFeaturedItem(int itemId) { return featuredTicker_.removeFeatured(itemId); }
    bool nextFeaturedBanner(int& outItemId, std::string& outBanner) { return featuredTicker_.getNextBanner(outItemId, outBanner); }

    void loadSavedNotification(const Notification& notif);
    int exportAllNotifications(Notification*& outNotifications) const;
};

#endif
