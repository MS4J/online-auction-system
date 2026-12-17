#ifndef ITEM_CATALOG_CPP
#define ITEM_CATALOG_CPP

#include "Models.cpp"

class ItemCatalog {
public:
    AuctionItem items[MAX];
    int count;
    int nextId;

    ItemCatalog() { count = 0; nextId = 1; }

    int createListing(string title, int catId, string catName, int sellerId,
                      string sellerName, double basePrice, long long hours) {
        if (count >= MAX || title.length() == 0 || basePrice <= 0 || hours <= 0) return -1;
        AuctionItem it;
        it.id = nextId++;
        it.title = title;
        it.categoryId = catId;
        it.categoryName = catName;
        it.sellerId = sellerId;
        it.sellerName = sellerName;
        it.basePrice = basePrice;
        it.closingTime = nowTime() + hours * 3600;
        it.status = AUCTION_ACTIVE;
        items[count++] = it;
        return it.id;
    }

    AuctionItem* findById(int id) {
        for (int i = 0; i < count; i++) {
            if (items[i].id == id) return &items[i];
        }
        return NULL;
    }

    bool removeById(int id) {
        for (int i = 0; i < count; i++) {
            if (items[i].id == id) {
                for (int j = i; j < count - 1; j++) items[j] = items[j + 1];
                count--;
                return true;
            }
        }
        return false;
    }

    // field: 1 = Price, 2 = Bids, 3 = ID
    bool comesBefore(AuctionItem a, AuctionItem b, int field, bool asc) {
        double va = (field == 1) ? (a.bidCount > 0 ? a.highestBid : a.basePrice) : (field == 2 ? a.bidCount : a.id);
        double vb = (field == 1) ? (b.bidCount > 0 ? b.highestBid : b.basePrice) : (field == 2 ? b.bidCount : b.id);
        return asc ? (va < vb) : (va > vb);
    }

    // Bubble Sort
    void bubbleSort(AuctionItem arr[], int n, int field, bool asc) {
        for (int i = 0; i < n - 1; i++) {
            for (int j = 0; j < n - 1 - i; j++) {
                if (comesBefore(arr[j + 1], arr[j], field, asc)) {
                    AuctionItem tmp = arr[j]; arr[j] = arr[j + 1]; arr[j + 1] = tmp;
                }
            }
        }
    }

    // Insertion Sort
    void insertionSort(AuctionItem arr[], int n, int field, bool asc) {
        for (int i = 1; i < n; i++) {
            AuctionItem key = arr[i];
            int j = i - 1;
            while (j >= 0 && comesBefore(key, arr[j], field, asc)) {
                arr[j + 1] = arr[j];
                j--;
            }
            arr[j + 1] = key;
        }
    }

    // Merge Sort: merge two sorted halves back into arr.
    void merge(AuctionItem arr[], int left, int mid, int right, int field, bool asc) {
        AuctionItem temp[MAX];
        int i = left, j = mid + 1, k = left;
        while (i <= mid && j <= right) {
            if (!comesBefore(arr[j], arr[i], field, asc)) temp[k++] = arr[i++];
            else temp[k++] = arr[j++];
        }
        while (i <= mid) temp[k++] = arr[i++];
        while (j <= right) temp[k++] = arr[j++];
        for (int x = left; x <= right; x++) arr[x] = temp[x];
    }

    void mergeSort(AuctionItem arr[], int left, int right, int field, bool asc) {
        if (left >= right) return;
        int mid = (left + right) / 2;
        mergeSort(arr, left, mid, field, asc);
        mergeSort(arr, mid + 1, right, field, asc);
        merge(arr, left, mid, right, field, asc);
    }

    // Recursive Binary Search by Item ID
    int binarySearch(AuctionItem arr[], int left, int right, int id) {
        if (left > right) return -1;
        int mid = (left + right) / 2;
        if (arr[mid].id == id) return mid;
        if (id < arr[mid].id) return binarySearch(arr, left, mid - 1, id);
        return binarySearch(arr, mid + 1, right, id);
    }
};

#endif
