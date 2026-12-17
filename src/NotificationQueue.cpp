#ifndef NOTIFICATION_QUEUE_CPP
#define NOTIFICATION_QUEUE_CPP

#include "Models.cpp"

// Linked-List Queue Node for FIFO Alerts (Lab 05).
struct AlertNode {
    Notification data;
    AlertNode* next;
    AlertNode(Notification n) { data = n; next = NULL; }
};

// Singly Linked List Node for Watchlist (Lab 02).
struct WatchNode {
    int userId, itemId;
    WatchNode* next;
    WatchNode(int u, int it) { userId = u; itemId = it; next = NULL; }
};

class NotificationQueue {
public:
    // Circular Array Queue for expired auctions (Lab 05).
    int closeQ[MAX];
    int cFront, cRear, cCount;

    // Linked-List Queue for pending notifications (Lab 05).
    AlertNode* qFront;
    AlertNode* qRear;

    // Dispatched inbox array + Watchlist Singly Linked List.
    Notification inbox[MAX];
    int inboxCount;
    int nextNotifId;
    WatchNode* wHead;

    NotificationQueue() {
        cFront = 0; cRear = 0; cCount = 0;
        qFront = NULL; qRear = NULL;
        inboxCount = 0; nextNotifId = 1;
        wHead = NULL;
    }

    void enqueueClose(int itemId) {
        if (cCount >= MAX) return;
        for (int i = 0; i < cCount; i++) {
            if (closeQ[(cFront + i) % MAX] == itemId) return;
        }
        closeQ[cRear] = itemId;
        cRear = (cRear + 1) % MAX;
        cCount++;
    }

    bool dequeueClose(int& outId) {
        if (cCount == 0) return false;
        outId = closeQ[cFront];
        cFront = (cFront + 1) % MAX;
        cCount--;
        return true;
    }

    void enqueueAlert(int userId, string msg) {
        Notification n;
        n.id = nextNotifId++;
        n.userId = userId;
        n.message = msg;
        n.isRead = false;
        AlertNode* node = new AlertNode(n);
        if (qRear == NULL) { qFront = qRear = node; }
        else { qRear->next = node; qRear = node; }
    }

    void dispatchAlerts() {
        while (qFront != NULL) {
            AlertNode* rem = qFront;
            if (inboxCount < MAX) inbox[inboxCount++] = rem->data;
            qFront = qFront->next;
            if (qFront == NULL) qRear = NULL;
            delete rem;
        }
    }

    void showInbox(int userId) {
        dispatchAlerts();
        int shown = 0;
        for (int i = inboxCount - 1; i >= 0; i--) {
            if (inbox[i].userId == userId) {
                cout << "  #" << inbox[i].id << (inbox[i].isRead ? " [READ] " : " [NEW] ")
                     << inbox[i].message << "\n";
                inbox[i].isRead = true;
                shown++;
            }
        }
        if (shown == 0) cout << "  (No notifications.)\n";
    }

    bool addWatch(int userId, int itemId) {
        for (WatchNode* cur = wHead; cur != NULL; cur = cur->next) {
            if (cur->userId == userId && cur->itemId == itemId) return false;
        }
        WatchNode* node = new WatchNode(userId, itemId);
        node->next = wHead;
        wHead = node;
        return true;
    }

    bool removeWatch(int userId, int itemId) {
        WatchNode* prev = NULL;
        for (WatchNode* cur = wHead; cur != NULL; prev = cur, cur = cur->next) {
            if (cur->userId == userId && cur->itemId == itemId) {
                if (prev == NULL) wHead = cur->next;
                else prev->next = cur->next;
                delete cur;
                return true;
            }
        }
        return false;
    }

    void clearWatchForItem(int itemId) {
        WatchNode* prev = NULL;
        WatchNode* cur = wHead;
        while (cur != NULL) {
            if (cur->itemId == itemId) {
                WatchNode* del = cur;
                cur = cur->next;
                if (prev == NULL) wHead = cur;
                else prev->next = cur;
                delete del;
            } else {
                prev = cur; cur = cur->next;
            }
        }
    }
};

#endif
