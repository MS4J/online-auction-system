#include "UserManager.h"

using namespace std;

UserManager::UserManager() : userCount_(0), nextUserId_(1) {
    for (int i = 0; i < BUCKET_COUNT; i++) buckets_[i] = nullptr;
}

UserManager::~UserManager() {
    clear();
}

// Polynomial rolling hash to map usernames into hash table buckets.
int UserManager::hashUsername(const string& username) const {
    string key = toLowerText(username);
    unsigned long long hash = 0;
    for (size_t i = 0; i < key.length(); i++) {
        hash = (hash * 31 + (unsigned char)key[i]) % BUCKET_COUNT;
    }
    return (int)hash;
}

UserHashNode* UserManager::findNodeByUsername(const string& username) const {
    string target = toLowerText(username);
    if (target.empty()) return nullptr;

    UserHashNode* cur = buckets_[hashUsername(target)];
    while (cur != nullptr) {
        if (toLowerText(cur->data.username) == target) return cur;
        cur = cur->next;
    }
    return nullptr;
}

UserHashNode* UserManager::findNodeById(int userId) const {
    if (userId <= 0) return nullptr;
    for (int i = 0; i < BUCKET_COUNT; i++) {
        for (UserHashNode* cur = buckets_[i]; cur != nullptr; cur = cur->next) {
            if (cur->data.userId == userId) return cur;
        }
    }
    return nullptr;
}

void UserManager::clear() {
    for (int i = 0; i < BUCKET_COUNT; i++) {
        UserHashNode* cur = buckets_[i];
        while (cur != nullptr) {
            UserHashNode* next = cur->next;
            delete cur;
            cur = next;
        }
        buckets_[i] = nullptr;
    }
    userCount_ = 0;
    nextUserId_ = 1;
}

void UserManager::ensureDefaultAdmin() {
    for (int i = 0; i < BUCKET_COUNT; i++) {
        for (UserHashNode* cur = buckets_[i]; cur != nullptr; cur = cur->next) {
            if (cur->data.role == UserRole::ADMIN) return;
        }
    }
    registerUser("admin", "admin123", "System Administrator", "admin@giki.edu.pk",
                 "Institute short name?", "GIKI", UserRole::ADMIN);
}

bool UserManager::registerUser(const string& username,
                               const string& password,
                               const string& fullName,
                               const string& email,
                               const string& securityQuestion,
                               const string& securityAnswer,
                               UserRole role,
                               User* outCreatedUser,
                               string* outError) {
    string cleanUsername = trimText(username);
    string cleanFullName = trimText(fullName);
    string cleanSecQ = trimText(securityQuestion);
    string cleanSecA = trimText(securityAnswer);

    if (cleanUsername.length() < 3) return failMsg(outError, "Username must be at least 3 characters long.");
    if (password.length() < 4) return failMsg(outError, "Password must be at least 4 characters long.");
    if (cleanFullName.empty()) return failMsg(outError, "Full name cannot be empty.");
    if (cleanSecQ.empty() || cleanSecA.empty())
        return failMsg(outError, "Security question and answer are required for password recovery.");
    if (usernameExists(cleanUsername))
        return failMsg(outError, "Username '" + cleanUsername + "' is already taken.");

    User user{nextUserId_++, cleanUsername, password, cleanFullName, trimText(email),
              cleanSecQ, cleanSecA, role, UserStatus::ACTIVE, role == UserRole::ADMIN, 100.0};

    // Insert at head of bucket chain.
    int idx = hashUsername(cleanUsername);
    UserHashNode* node = new UserHashNode(user);
    node->next = buckets_[idx];
    buckets_[idx] = node;
    userCount_++;

    if (outCreatedUser) *outCreatedUser = user;
    return true;
}

bool UserManager::insertLoadedUser(const User& user) {
    if (user.userId <= 0 || trimText(user.username).empty()) return false;
    if (usernameExists(user.username) || findById(user.userId) != nullptr) return false;

    int idx = hashUsername(user.username);
    UserHashNode* node = new UserHashNode(user);
    node->next = buckets_[idx];
    buckets_[idx] = node;
    userCount_++;
    if (user.userId >= nextUserId_) nextUserId_ = user.userId + 1;
    return true;
}

User* UserManager::login(const string& username, const string& password, string* outError) {
    User* user = findByUsername(username);
    if (!user) return failMsg(outError, "Account not found for username '" + trimText(username) + "'."), nullptr;
    if (user->password != password) return failMsg(outError, "Incorrect password."), nullptr;
    if (user->status == UserStatus::SUSPENDED)
        return failMsg(outError, "This account has been suspended by an Administrator."), nullptr;
    return user;
}

bool UserManager::getSecurityQuestion(const string& username, string& outQuestion) const {
    User* user = findByUsername(username);
    if (!user) return false;
    outQuestion = user->securityQuestion;
    return true;
}

bool UserManager::recoverPassword(const string& username,
                                  const string& securityAnswer,
                                  const string& newPassword,
                                  string* outError) {
    User* user = findByUsername(username);
    if (!user) return failMsg(outError, "User not found.");
    if (toLowerText(user->securityAnswer) != toLowerText(securityAnswer))
        return failMsg(outError, "Security answer does not match.");
    if (newPassword.length() < 4) return failMsg(outError, "New password must be at least 4 characters long.");

    user->password = newPassword;
    return true;
}

User* UserManager::findByUsername(const string& username) const {
    UserHashNode* node = findNodeByUsername(username);
    return node ? &node->data : nullptr;
}

User* UserManager::findById(int userId) const {
    UserHashNode* node = findNodeById(userId);
    return node ? &node->data : nullptr;
}

bool UserManager::usernameExists(const string& username) const {
    return findNodeByUsername(username) != nullptr;
}

bool UserManager::verifyUser(int userId) {
    User* user = findById(userId);
    if (!user) return false;
    user->isVerified = true;
    return true;
}

bool UserManager::suspendUser(int userId) {
    User* user = findById(userId);
    if (!user || user->role == UserRole::ADMIN) return false;
    user->status = UserStatus::SUSPENDED;
    return true;
}

bool UserManager::activateUser(int userId) {
    User* user = findById(userId);
    if (!user) return false;
    user->status = UserStatus::ACTIVE;
    return true;
}

bool UserManager::deleteUser(int userId, string* outError) {
    int adminCount = 0;
    for (int i = 0; i < BUCKET_COUNT; i++) {
        for (UserHashNode* cur = buckets_[i]; cur != nullptr; cur = cur->next) {
            if (cur->data.role == UserRole::ADMIN) adminCount++;
        }
    }

    for (int i = 0; i < BUCKET_COUNT; i++) {
        UserHashNode* prev = nullptr;
        UserHashNode* cur = buckets_[i];
        while (cur != nullptr) {
            if (cur->data.userId == userId) {
                if (cur->data.role == UserRole::ADMIN &&
                    (adminCount <= 1 || toLowerText(cur->data.username) == "admin")) {
                    return failMsg(outError, "Cannot delete the primary administrator account.");
                }
                if (prev == nullptr) buckets_[i] = cur->next;
                else prev->next = cur->next;
                delete cur;
                userCount_--;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
    }
    return failMsg(outError, "User ID not found.");
}

bool UserManager::updateTrustScore(int userId, double newTrustScore) {
    User* user = findById(userId);
    if (!user) return false;
    if (newTrustScore < 0.0) newTrustScore = 0.0;
    if (newTrustScore > 100.0) newTrustScore = 100.0;
    user->trustScore = newTrustScore;
    return true;
}

int UserManager::exportAllUsers(User*& outUsers) const {
    if (userCount_ <= 0) {
        outUsers = nullptr;
        return 0;
    }

    outUsers = new User[userCount_];
    int n = 0;
    for (int i = 0; i < BUCKET_COUNT; i++) {
        for (UserHashNode* cur = buckets_[i]; cur != nullptr; cur = cur->next) {
            outUsers[n++] = cur->data;
        }
    }

    // Insertion sort by userId for clean saving and reports.
    for (int i = 1; i < n; i++) {
        User key = outUsers[i];
        int j = i - 1;
        while (j >= 0 && outUsers[j].userId > key.userId) {
            outUsers[j + 1] = outUsers[j];
            j--;
        }
        outUsers[j + 1] = key;
    }
    return n;
}
