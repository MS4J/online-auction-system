#ifndef NOTIFICATION_QUEUE_CPP
#define NOTIFICATION_QUEUE_CPP

#include "Models.cpp"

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
    string title;
    double currentPrice;
    FeaturedTickerNode* next;

    FeaturedTickerNode(int id, const string& t, double p)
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

    void resize(int newCapacity) {
        int* buf = new int[newCapacity];
        for (int i = 0; i < count_; i++) buf[i] = itemIds_[(frontIndex_ + i) % capacity_];
        delete[] itemIds_;
        itemIds_ = buf;
        frontIndex_ = 0;
        rearIndex_ = count_;
        capacity_ = newCapacity;
    }

    bool contains(int itemId) const {
        for (int i = 0; i < count_; i++) {
            if (itemIds_[(frontIndex_ + i) % capacity_] == itemId) return true;
        }
        return false;
    }

public:
    ClosingArrayQueue() : frontIndex_(0), rearIndex_(0), count_(0), capacity_(32) {
        itemIds_ = new int[capacity_];
    }

    ~ClosingArrayQueue() { delete[] itemIds_; }

    bool enqueue(int itemId) {
        if (itemId <= 0 || contains(itemId)) return false;
        if (count_ >= capacity_) resize(capacity_ * 2);
        itemIds_[rearIndex_] = itemId;
        rearIndex_ = (rearIndex_ + 1) % capacity_;
        count_++;
        return true;
    }

    bool dequeue(int& outItemId) {
        if (count_ == 0) return false;
        outItemId = itemIds_[frontIndex_];
        frontIndex_ = (frontIndex_ + 1) % capacity_;
        count_--;
        return true;
    }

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

    void enqueue(const Notification& notif) {
        AlertQueueNode* node = new AlertQueueNode(notif);
        if (!rear_) front_ = rear_ = node;
        else {
            rear_->next = node;
            rear_ = node;
        }
    }

    bool dequeue(Notification& outNotif) {
        if (!front_) return false;
        AlertQueueNode* removed = front_;
        outNotif = removed->data;
        front_ = front_->next;
        if (!front_) rear_ = nullptr;
        delete removed;
        return true;
    }

    void clear() {
        while (front_) {
            AlertQueueNode* next = front_->next;
            delete front_;
            front_ = next;
        }
        rear_ = nullptr;
    }
};

// Singly Linked List: maps users to watched items.
class WatchlistSinglyList {
private:
    WatchlistNode* head_;
    int count_;

public:
    WatchlistSinglyList() : head_(nullptr), count_(0) {}
    ~WatchlistSinglyList() { clear(); }

    bool add(int userId, int itemId) {
        for (WatchlistNode* cur = head_; cur; cur = cur->next) {
            if (cur->userId == userId && cur->itemId == itemId) return false;
        }
        WatchlistNode* node = new WatchlistNode(userId, itemId);
        node->next = head_;
        head_ = node;
        count_++;
        return true;
    }

    bool remove(int userId, int itemId) {
        WatchlistNode* prev = nullptr;
        for (WatchlistNode* cur = head_; cur; prev = cur, cur = cur->next) {
            if (cur->userId == userId && cur->itemId == itemId) {
                if (!prev) head_ = cur->next;
                else prev->next = cur->next;
                delete cur;
                count_--;
                return true;
            }
        }
        return false;
    }

    int removeAllForItem(int itemId) {
        int removed = 0;
        WatchlistNode* prev = nullptr;
        WatchlistNode* cur = head_;
        while (cur) {
            if (cur->itemId == itemId) {
                WatchlistNode* doomed = cur;
                cur = cur->next;
                if (!prev) head_ = cur;
                else prev->next = cur;
                delete doomed;
                count_--;
                removed++;
            } else {
                prev = cur;
                cur = cur->next;
            }
        }
        return removed;
    }

    int getItemsForUser(int userId, int*& outItemIds) const {
        if (count_ <= 0) { outItemIds = nullptr; return 0; }
        outItemIds = new int[count_];
        int n = 0;
        for (WatchlistNode* cur = head_; cur; cur = cur->next) {
            if (cur->userId == userId) outItemIds[n++] = cur->itemId;
        }
        if (n == 0) { delete[] outItemIds; outItemIds = nullptr; }
        return n;
    }

    int getWatchersForItem(int itemId, int*& outUserIds) const {
        if (count_ <= 0) { outUserIds = nullptr; return 0; }
        outUserIds = new int[count_];
        int n = 0;
        for (WatchlistNode* cur = head_; cur; cur = cur->next) {
            if (cur->itemId == itemId) outUserIds[n++] = cur->userId;
        }
        if (n == 0) { delete[] outUserIds; outUserIds = nullptr; }
        return n;
    }

    void clear() {
        while (head_) {
            WatchlistNode* next = head_->next;
            delete head_;
            head_ = next;
        }
        count_ = 0;
    }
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

    void upsertFeatured(int itemId, const string& title, double currentPrice) {
        if (itemId <= 0) return;
        if (tail_) {
            FeaturedTickerNode* cur = tail_->next;
            for (int i = 0; i < count_; i++) {
                if (cur->itemId == itemId) {
                    cur->title = title;
                    cur->currentPrice = currentPrice;
                    return;
                }
                cur = cur->next;
            }
        }
        FeaturedTickerNode* node = new FeaturedTickerNode(itemId, title, currentPrice);
        if (!tail_) {
            node->next = node;
            tail_ = cursor_ = node;
        } else {
            node->next = tail_->next;
            tail_->next = node;
            tail_ = node;
        }
        count_++;
    }

    bool removeFeatured(int itemId) {
        if (!tail_ || count_ == 0) return false;
        FeaturedTickerNode* prev = tail_;
        FeaturedTickerNode* cur = tail_->next;
        for (int i = 0; i < count_; i++) {
            if (cur->itemId == itemId) {
                if (count_ == 1) {
                    delete cur;
                    tail_ = cursor_ = nullptr;
                    count_ = 0;
                    return true;
                }
                prev->next = cur->next;
                if (cur == tail_) tail_ = prev;
                if (cur == cursor_) cursor_ = cur->next;
                delete cur;
                count_--;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    bool getNextBanner(int& outItemId, string& outBanner) {
        if (!cursor_ || count_ == 0) return false;
        outItemId = cursor_->itemId;
        outBanner = "[Featured #" + to_string(cursor_->itemId) + "] " + cursor_->title +
                    " | Current Price: PKR " + formatMoney(cursor_->currentPrice);
        cursor_ = cursor_->next;
        return true;
    }

    void clear() {
        if (!tail_) return;
        FeaturedTickerNode* cur = tail_->next;
        tail_->next = nullptr;
        while (cur) {
            FeaturedTickerNode* next = cur->next;
            delete cur;
            cur = next;
        }
        tail_ = cursor_ = nullptr;
        count_ = 0;
    }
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

    void appendToInbox(const Notification& notif) {
        if (inboxCount_ >= inboxCapacity_) growArray(dispatchedInbox_, inboxCount_, inboxCapacity_);
        dispatchedInbox_[inboxCount_++] = notif;
    }

public:
    NotificationQueue() : inboxCount_(0), inboxCapacity_(32), nextNotificationId_(1) {
        dispatchedInbox_ = new Notification[inboxCapacity_];
    }

    ~NotificationQueue() {
        clear();
        delete[] dispatchedInbox_;
    }

    void clear() {
        closingQueue_.clear();
        pendingAlerts_.clear();
        watchlist_.clear();
        featuredTicker_.clear();
        inboxCount_ = 0;
        nextNotificationId_ = 1;
    }

    bool enqueueClosingAuction(int itemId) { return closingQueue_.enqueue(itemId); }
    bool dequeueClosingAuction(int& outItemId) { return closingQueue_.dequeue(outItemId); }

    int enqueueNotification(int recipientUserId, int relatedItemId, NotificationType type, const string& message) {
        if (recipientUserId <= 0) return -1;
        int id = nextNotificationId_++;
        pendingAlerts_.enqueue(Notification{id, recipientUserId, relatedItemId, type, message, getCurrentTimestamp(), false});
        return id;
    }

    int dispatchPendingNotifications() {
        int count = 0;
        Notification cur;
        // Queue: first notification in, first out.
        while (pendingAlerts_.dequeue(cur)) {
            appendToInbox(cur);
            count++;
        }
        return count;
    }

    int getUnreadForUser(int userId, Notification*& outNotifications, bool markAsRead = true) {
        dispatchPendingNotifications();
        if (inboxCount_ <= 0) { outNotifications = nullptr; return 0; }
        outNotifications = new Notification[inboxCount_];
        int n = 0;
        for (int i = 0; i < inboxCount_; i++) {
            if (dispatchedInbox_[i].recipientUserId == userId && !dispatchedInbox_[i].isRead) {
                outNotifications[n++] = dispatchedInbox_[i];
                if (markAsRead) dispatchedInbox_[i].isRead = true;
            }
        }
        if (n == 0) { delete[] outNotifications; outNotifications = nullptr; }
        return n;
    }

    int getAllForUser(int userId, Notification*& outNotifications) const {
        if (inboxCount_ <= 0) { outNotifications = nullptr; return 0; }
        outNotifications = new Notification[inboxCount_];
        int n = 0;
        for (int i = 0; i < inboxCount_; i++) {
            if (dispatchedInbox_[i].recipientUserId == userId) outNotifications[n++] = dispatchedInbox_[i];
        }
        if (n == 0) { delete[] outNotifications; outNotifications = nullptr; }
        return n;
    }

    int getUnreadCountForUser(int userId) const {
        int unread = 0;
        for (int i = 0; i < inboxCount_; i++) {
            if (dispatchedInbox_[i].recipientUserId == userId && !dispatchedInbox_[i].isRead) unread++;
        }
        return unread;
    }

    bool addToWatchlist(int userId, int itemId) { return watchlist_.add(userId, itemId); }
    bool removeFromWatchlist(int userId, int itemId) { return watchlist_.remove(userId, itemId); }
    int clearWatchersForItem(int itemId) { return watchlist_.removeAllForItem(itemId); }
    int getWatchlistItems(int userId, int*& outItemIds) const { return watchlist_.getItemsForUser(userId, outItemIds); }
    int getWatchersForItem(int itemId, int*& outUserIds) const { return watchlist_.getWatchersForItem(itemId, outUserIds); }

    void upsertFeaturedItem(int itemId, const string& title, double price) { featuredTicker_.upsertFeatured(itemId, title, price); }
    bool removeFeaturedItem(int itemId) { return featuredTicker_.removeFeatured(itemId); }
    bool nextFeaturedBanner(int& outItemId, string& outBanner) { return featuredTicker_.getNextBanner(outItemId, outBanner); }

    void loadSavedNotification(const Notification& notif) {
        if (notif.notificationId <= 0) return;
        appendToInbox(notif);
        if (notif.notificationId >= nextNotificationId_) nextNotificationId_ = notif.notificationId + 1;
    }

    int exportAllNotifications(Notification*& outNotifications) const {
        if (inboxCount_ <= 0) { outNotifications = nullptr; return 0; }
        outNotifications = new Notification[inboxCount_];
        for (int i = 0; i < inboxCount_; i++) outNotifications[i] = dispatchedInbox_[i];
        return inboxCount_;
    }
};

#endif
