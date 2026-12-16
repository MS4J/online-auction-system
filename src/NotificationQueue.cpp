#include "NotificationQueue.h"
#include <iomanip>
#include <sstream>

using namespace std;

static string formatBannerPrice(double price) {
    ostringstream oss;
    oss << fixed << setprecision(2) << price;
    return oss.str();
}

ClosingArrayQueue::ClosingArrayQueue(int initialCapacity)
    : itemIds_(nullptr),
      frontIndex_(0),
      rearIndex_(0),
      count_(0),
      capacity_(initialCapacity > 0 ? initialCapacity : 32) {
    itemIds_ = new int[capacity_];
}

ClosingArrayQueue::~ClosingArrayQueue() {
    delete[] itemIds_;
    itemIds_ = nullptr;
    count_ = 0;
    capacity_ = 0;
}

void ClosingArrayQueue::resize(int newCapacity) {
    if (newCapacity <= capacity_) {
        return;
    }
    int* newBuffer = new int[newCapacity];
    for (int i = 0; i < count_; i++) {
        newBuffer[i] = itemIds_[(frontIndex_ + i) % capacity_];
    }
    delete[] itemIds_;
    itemIds_ = newBuffer;
    frontIndex_ = 0;
    rearIndex_ = count_;
    capacity_ = newCapacity;
}

bool ClosingArrayQueue::contains(int itemId) const {
    for (int i = 0; i < count_; i++) {
        if (itemIds_[(frontIndex_ + i) % capacity_] == itemId) {
            return true;
        }
    }
    return false;
}

bool ClosingArrayQueue::enqueue(int itemId) {
    if (itemId <= 0 || contains(itemId)) {
        return false;
    }
    if (count_ >= capacity_) {
        resize(capacity_ * 2);
    }
    itemIds_[rearIndex_] = itemId;
    rearIndex_ = (rearIndex_ + 1) % capacity_;
    count_++;
    return true;
}

bool ClosingArrayQueue::dequeue(int& outItemId) {
    if (count_ == 0) {
        return false;
    }
    outItemId = itemIds_[frontIndex_];
    frontIndex_ = (frontIndex_ + 1) % capacity_;
    count_--;
    return true;
}

bool ClosingArrayQueue::peek(int& outItemId) const {
    if (count_ == 0) {
        return false;
    }
    outItemId = itemIds_[frontIndex_];
    return true;
}

bool ClosingArrayQueue::isEmpty() const {
    return count_ == 0;
}

int ClosingArrayQueue::size() const {
    return count_;
}

void ClosingArrayQueue::clear() {
    frontIndex_ = 0;
    rearIndex_ = 0;
    count_ = 0;
}

AlertLinkedListQueue::AlertLinkedListQueue()
    : front_(nullptr),
      rear_(nullptr),
      count_(0) {}

AlertLinkedListQueue::~AlertLinkedListQueue() {
    clear();
}

void AlertLinkedListQueue::enqueue(const Notification& notif) {
    AlertQueueNode* node = new AlertQueueNode(notif);
    if (rear_ == nullptr) {
        front_ = node;
        rear_ = node;
    } else {
        rear_->next = node;
        rear_ = node;
    }
    count_++;
}

bool AlertLinkedListQueue::dequeue(Notification& outNotif) {
    if (front_ == nullptr) {
        return false;
    }
    AlertQueueNode* removed = front_;
    outNotif = removed->data;
    front_ = front_->next;
    if (front_ == nullptr) {
        rear_ = nullptr;
    }
    delete removed;
    count_--;
    return true;
}

bool AlertLinkedListQueue::peek(Notification& outNotif) const {
    if (front_ == nullptr) {
        return false;
    }
    outNotif = front_->data;
    return true;
}

bool AlertLinkedListQueue::isEmpty() const {
    return front_ == nullptr;
}

int AlertLinkedListQueue::size() const {
    return count_;
}

void AlertLinkedListQueue::clear() {
    AlertQueueNode* current = front_;
    while (current != nullptr) {
        AlertQueueNode* nextNode = current->next;
        delete current;
        current = nextNode;
    }
    front_ = nullptr;
    rear_ = nullptr;
    count_ = 0;
}

WatchlistSinglyList::WatchlistSinglyList()
    : head_(nullptr),
      count_(0) {}

WatchlistSinglyList::~WatchlistSinglyList() {
    clear();
}

bool WatchlistSinglyList::contains(int userId, int itemId) const {
    const WatchlistNode* current = head_;
    while (current != nullptr) {
        if (current->userId == userId && current->itemId == itemId) {
            return true;
        }
        current = current->next;
    }
    return false;
}

bool WatchlistSinglyList::add(int userId, int itemId) {
    if (userId <= 0 || itemId <= 0 || contains(userId, itemId)) {
        return false;
    }
    WatchlistNode* node = new WatchlistNode(userId, itemId);
    node->next = head_;
    head_ = node;
    count_++;
    return true;
}

bool WatchlistSinglyList::remove(int userId, int itemId) {
    WatchlistNode* prev = nullptr;
    WatchlistNode* current = head_;
    while (current != nullptr) {
        if (current->userId == userId && current->itemId == itemId) {
            if (prev == nullptr) {
                head_ = current->next;
            } else {
                prev->next = current->next;
            }
            delete current;
            count_--;
            return true;
        }
        prev = current;
        current = current->next;
    }
    return false;
}

int WatchlistSinglyList::removeAllForItem(int itemId) {
    int removed = 0;
    WatchlistNode* prev = nullptr;
    WatchlistNode* current = head_;
    while (current != nullptr) {
        if (current->itemId == itemId) {
            WatchlistNode* doomed = current;
            current = current->next;
            if (prev == nullptr) {
                head_ = current;
            } else {
                prev->next = current;
            }
            delete doomed;
            count_--;
            removed++;
        } else {
            prev = current;
            current = current->next;
        }
    }
    return removed;
}

int WatchlistSinglyList::getItemsForUser(int userId, int*& outItemIds) const {
    int matchCount = 0;
    for (const WatchlistNode* cur = head_; cur != nullptr; cur = cur->next) {
        if (cur->userId == userId) {
            matchCount++;
        }
    }
    if (matchCount == 0) {
        outItemIds = nullptr;
        return 0;
    }

    outItemIds = new int[matchCount];
    int writeIdx = 0;
    for (const WatchlistNode* cur = head_; cur != nullptr; cur = cur->next) {
        if (cur->userId == userId) {
            outItemIds[writeIdx++] = cur->itemId;
        }
    }
    return writeIdx;
}

int WatchlistSinglyList::getWatchersForItem(int itemId, int*& outUserIds) const {
    int matchCount = 0;
    for (const WatchlistNode* cur = head_; cur != nullptr; cur = cur->next) {
        if (cur->itemId == itemId) {
            matchCount++;
        }
    }
    if (matchCount == 0) {
        outUserIds = nullptr;
        return 0;
    }

    outUserIds = new int[matchCount];
    int writeIdx = 0;
    for (const WatchlistNode* cur = head_; cur != nullptr; cur = cur->next) {
        if (cur->itemId == itemId) {
            outUserIds[writeIdx++] = cur->userId;
        }
    }
    return writeIdx;
}

int WatchlistSinglyList::size() const {
    return count_;
}

void WatchlistSinglyList::clear() {
    WatchlistNode* current = head_;
    while (current != nullptr) {
        WatchlistNode* nextNode = current->next;
        delete current;
        current = nextNode;
    }
    head_ = nullptr;
    count_ = 0;
}

FeaturedCircularList::FeaturedCircularList()
    : tail_(nullptr),
      cursor_(nullptr),
      count_(0) {}

FeaturedCircularList::~FeaturedCircularList() {
    clear();
}

void FeaturedCircularList::upsertFeatured(int itemId,
                                          const string& title,
                                          double currentPrice) {
    if (itemId <= 0) {
        return;
    }

    if (tail_ != nullptr) {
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
    if (tail_ == nullptr) {
        // First node points to itself to keep the list circular.
        node->next = node;
        tail_ = node;
        cursor_ = node;
    } else {
        node->next = tail_->next;
        tail_->next = node;
        tail_ = node;
    }
    count_++;
}

bool FeaturedCircularList::removeFeatured(int itemId) {
    if (tail_ == nullptr || count_ == 0) {
        return false;
    }

    FeaturedTickerNode* prev = tail_;
    FeaturedTickerNode* current = tail_->next;

    for (int i = 0; i < count_; i++) {
        if (current->itemId == itemId) {
            if (count_ == 1) {
                delete current;
                tail_ = nullptr;
                cursor_ = nullptr;
                count_ = 0;
                return true;
            }

            prev->next = current->next;
            if (current == tail_) {
                tail_ = prev;
            }
            if (current == cursor_) {
                cursor_ = current->next;
            }
            delete current;
            count_--;
            return true;
        }
        prev = current;
        current = current->next;
    }
    return false;
}

bool FeaturedCircularList::getNextBanner(int& outItemId, string& outBanner) {
    if (cursor_ == nullptr || count_ == 0) {
        return false;
    }

    outItemId = cursor_->itemId;
    outBanner = "[Featured #" + to_string(cursor_->itemId) + "] " +
                cursor_->title + " | Current Price: PKR " +
                formatBannerPrice(cursor_->currentPrice);

    cursor_ = cursor_->next;
    return true;
}

int FeaturedCircularList::getRotatingSnapshot(int maxItems, string*& outBanners) const {
    if (cursor_ == nullptr || count_ == 0 || maxItems <= 0) {
        outBanners = nullptr;
        return 0;
    }

    int limit = (count_ < maxItems) ? count_ : maxItems;
    outBanners = new string[limit];

    const FeaturedTickerNode* cur = cursor_;
    for (int i = 0; i < limit; i++) {
        outBanners[i] = "[Featured #" + to_string(cur->itemId) + "] " +
                        cur->title + " | Current Price: PKR " +
                        formatBannerPrice(cur->currentPrice);
        cur = cur->next;
    }
    return limit;
}

bool FeaturedCircularList::isEmpty() const {
    return count_ == 0;
}

int FeaturedCircularList::size() const {
    return count_;
}

void FeaturedCircularList::clear() {
    if (tail_ == nullptr) {
        return;
    }
    // Break the circle before deleting nodes linearly.
    FeaturedTickerNode* head = tail_->next;
    tail_->next = nullptr;

    FeaturedTickerNode* current = head;
    while (current != nullptr) {
        FeaturedTickerNode* nextNode = current->next;
        delete current;
        current = nextNode;
    }
    tail_ = nullptr;
    cursor_ = nullptr;
    count_ = 0;
}

NotificationQueue::NotificationQueue()
    : dispatchedInbox_(nullptr),
      inboxCount_(0),
      inboxCapacity_(32),
      nextNotificationId_(1) {
    dispatchedInbox_ = new Notification[inboxCapacity_];
}

NotificationQueue::~NotificationQueue() {
    clear();
    delete[] dispatchedInbox_;
    dispatchedInbox_ = nullptr;
}

void NotificationQueue::resizeInbox(int newCapacity) {
    if (newCapacity <= inboxCapacity_) {
        return;
    }
    Notification* newBuf = new Notification[newCapacity];
    for (int i = 0; i < inboxCount_; i++) {
        newBuf[i] = dispatchedInbox_[i];
    }
    delete[] dispatchedInbox_;
    dispatchedInbox_ = newBuf;
    inboxCapacity_ = newCapacity;
}

void NotificationQueue::appendToInbox(const Notification& notif) {
    if (inboxCount_ >= inboxCapacity_) {
        resizeInbox(inboxCapacity_ * 2);
    }
    dispatchedInbox_[inboxCount_++] = notif;
}

void NotificationQueue::clear() {
    closingQueue_.clear();
    pendingAlerts_.clear();
    watchlist_.clear();
    featuredTicker_.clear();
    inboxCount_ = 0;
    nextNotificationId_ = 1;
}

bool NotificationQueue::enqueueClosingAuction(int itemId) {
    return closingQueue_.enqueue(itemId);
}

bool NotificationQueue::dequeueClosingAuction(int& outItemId) {
    return closingQueue_.dequeue(outItemId);
}

bool NotificationQueue::hasPendingClosings() const {
    return !closingQueue_.isEmpty();
}

int NotificationQueue::getPendingClosingCount() const {
    return closingQueue_.size();
}

int NotificationQueue::enqueueNotification(int recipientUserId,
                                           int relatedItemId,
                                           NotificationType type,
                                           const string& message) {
    if (recipientUserId <= 0) {
        return -1;
    }
    int assignedId = nextNotificationId_++;
    Notification notif(assignedId,
                       recipientUserId,
                       relatedItemId,
                       type,
                       message,
                       getCurrentTimestamp(),
                       false);
    pendingAlerts_.enqueue(notif);
    return assignedId;
}

int NotificationQueue::dispatchPendingNotifications() {
    int dispatched = 0;
    Notification current;
    while (pendingAlerts_.dequeue(current)) {
        appendToInbox(current);
        dispatched++;
    }
    return dispatched;
}

int NotificationQueue::getUnreadForUser(int userId,
                                        Notification*& outNotifications,
                                        bool markAsRead) {
    // Deliver any queued alerts to the inbox before reading.
    dispatchPendingNotifications();

    int matchCount = 0;
    for (int i = 0; i < inboxCount_; i++) {
        if (dispatchedInbox_[i].recipientUserId == userId && !dispatchedInbox_[i].isRead) {
            matchCount++;
        }
    }
    if (matchCount == 0) {
        outNotifications = nullptr;
        return 0;
    }

    outNotifications = new Notification[matchCount];
    int writeIdx = 0;
    for (int i = 0; i < inboxCount_; i++) {
        if (dispatchedInbox_[i].recipientUserId == userId && !dispatchedInbox_[i].isRead) {
            outNotifications[writeIdx++] = dispatchedInbox_[i];
            if (markAsRead) {
                dispatchedInbox_[i].isRead = true;
            }
        }
    }
    return writeIdx;
}

int NotificationQueue::getAllForUser(int userId,
                                     Notification*& outNotifications) const {
    int matchCount = 0;
    for (int i = 0; i < inboxCount_; i++) {
        if (dispatchedInbox_[i].recipientUserId == userId) {
            matchCount++;
        }
    }
    if (matchCount == 0) {
        outNotifications = nullptr;
        return 0;
    }

    outNotifications = new Notification[matchCount];
    int writeIdx = 0;
    for (int i = 0; i < inboxCount_; i++) {
        if (dispatchedInbox_[i].recipientUserId == userId) {
            outNotifications[writeIdx++] = dispatchedInbox_[i];
        }
    }
    return writeIdx;
}

int NotificationQueue::getUnreadCountForUser(int userId) const {
    int unread = 0;
    for (int i = 0; i < inboxCount_; i++) {
        if (dispatchedInbox_[i].recipientUserId == userId && !dispatchedInbox_[i].isRead) {
            unread++;
        }
    }
    return unread;
}

bool NotificationQueue::addToWatchlist(int userId, int itemId) {
    return watchlist_.add(userId, itemId);
}

bool NotificationQueue::removeFromWatchlist(int userId, int itemId) {
    return watchlist_.remove(userId, itemId);
}

int NotificationQueue::clearWatchersForItem(int itemId) {
    return watchlist_.removeAllForItem(itemId);
}

int NotificationQueue::getWatchlistItems(int userId, int*& outItemIds) const {
    return watchlist_.getItemsForUser(userId, outItemIds);
}

int NotificationQueue::getWatchersForItem(int itemId, int*& outUserIds) const {
    return watchlist_.getWatchersForItem(itemId, outUserIds);
}

void NotificationQueue::upsertFeaturedItem(int itemId,
                                           const string& title,
                                           double currentPrice) {
    featuredTicker_.upsertFeatured(itemId, title, currentPrice);
}

bool NotificationQueue::removeFeaturedItem(int itemId) {
    return featuredTicker_.removeFeatured(itemId);
}

bool NotificationQueue::nextFeaturedBanner(int& outItemId, string& outBanner) {
    return featuredTicker_.getNextBanner(outItemId, outBanner);
}

int NotificationQueue::getFeaturedSnapshot(int maxItems, string*& outBanners) const {
    return featuredTicker_.getRotatingSnapshot(maxItems, outBanners);
}

void NotificationQueue::loadSavedNotification(const Notification& notif) {
    if (notif.notificationId <= 0) {
        return;
    }
    appendToInbox(notif);
    if (notif.notificationId >= nextNotificationId_) {
        nextNotificationId_ = notif.notificationId + 1;
    }
}

int NotificationQueue::exportAllNotifications(Notification*& outNotifications) const {
    if (inboxCount_ <= 0) {
        outNotifications = nullptr;
        return 0;
    }
    outNotifications = new Notification[inboxCount_];
    for (int i = 0; i < inboxCount_; i++) {
        outNotifications[i] = dispatchedInbox_[i];
    }
    return inboxCount_;
}