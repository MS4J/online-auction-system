// ============================================================================
// File: src/UserManager.cpp
// Project: Online Auction Management System (CS-222 DSA Semester Project)
// Feature: Feature 1 — User Registration, Login & Role Management
// DSA Concepts:
//   - Custom Hash Map with Separate Chaining (UserHashNode linked lists)
//   - Polynomial Rolling Hash (base 31, prime table size 101)
// ============================================================================

#include "UserManager.h"
#include <cctype>

using namespace std;

// Helper to trim leading and trailing spaces from a string
static string trimWhitespace(const string& text) {
    size_t start = 0;
    while (start < text.length() && isspace((unsigned char)text[start])) {
        start++;
    }

    size_t end = text.length();
    while (end > start && isspace((unsigned char)text[end - 1])) {
        end--;
    }

    return text.substr(start, end - start);
}

// Helper to trim and convert a string to lowercase (for usernames & security answers)
static string normalizeText(const string& text) {
    string trimmed = trimWhitespace(text);
    for (size_t i = 0; i < trimmed.length(); i++) {
        trimmed[i] = (char)tolower((unsigned char)trimmed[i]);
    }
    return trimmed;
}

// ============================================================================
// Constructor & Destructor
// ============================================================================

UserManager::UserManager(int bucketCount)
    : buckets_(nullptr),
      bucketCount_(bucketCount > 0 ? bucketCount : DEFAULT_BUCKET_COUNT),
      userCount_(0),
      nextUserId_(1) {
    buckets_ = new UserHashNode*[bucketCount_];
    for (int i = 0; i < bucketCount_; i++) {
        buckets_[i] = nullptr;
    }
}

UserManager::~UserManager() {
    clear();
    delete[] buckets_;
    buckets_ = nullptr;
}

// ============================================================================
// Private Hashing & Normalization Helpers
// ============================================================================

string UserManager::normalizeUsername(const string& username) const {
    return normalizeText(username);
}

int UserManager::hashUsername(const string& username) const {
    string normalized = normalizeUsername(username);
    unsigned long long hash = 0;
    const unsigned long long primeBase = 31;
    const unsigned long long mod = (unsigned long long)bucketCount_;

    for (size_t i = 0; i < normalized.length(); i++) {
        hash = (hash * primeBase + (unsigned char)normalized[i]) % mod;
    }
    return (int)hash;
}

// ============================================================================
// Lifecycle & Default Admin Seeding
// ============================================================================

void UserManager::clear() {
    for (int i = 0; i < bucketCount_; i++) {
        UserHashNode* current = buckets_[i];
        while (current != nullptr) {
            UserHashNode* nextNode = current->next;
            delete current;
            current = nextNode;
        }
        buckets_[i] = nullptr;
    }
    userCount_ = 0;
    nextUserId_ = 1;
}

void UserManager::ensureDefaultAdmin() {
    // Check if an admin account already exists in the hash table
    for (int i = 0; i < bucketCount_; i++) {
        UserHashNode* current = buckets_[i];
        while (current != nullptr) {
            if (current->data.role == UserRole::ADMIN) {
                return;
            }
            current = current->next;
        }
    }

    // Seed default System Administrator if none exists
    if (!usernameExists("admin")) {
        registerUser("admin",
                     "admin123",
                     "System Administrator",
                     "admin@giki.edu.pk",
                     "Institute short name?",
                     "GIKI",
                     UserRole::ADMIN,
                     nullptr,
                     nullptr);
    }
}

// ============================================================================
// Registration, Loading, Login & Password Recovery
// ============================================================================

bool UserManager::registerUser(const string& username,
                               const string& password,
                               const string& fullName,
                               const string& email,
                               const string& securityQuestion,
                               const string& securityAnswer,
                               UserRole role,
                               User* outCreatedUser,
                               string* outError) {
    string cleanUsername = trimWhitespace(username);
    string cleanFullName = trimWhitespace(fullName);
    string cleanEmail = trimWhitespace(email);
    string cleanSecQ = trimWhitespace(securityQuestion);
    string cleanSecA = trimWhitespace(securityAnswer);

    if (cleanUsername.length() < 3) {
        if (outError != nullptr) {
            *outError = "Username must be at least 3 characters long.";
        }
        return false;
    }
    if (password.length() < 4) {
        if (outError != nullptr) {
            *outError = "Password must be at least 4 characters long.";
        }
        return false;
    }
    if (cleanFullName.empty()) {
        if (outError != nullptr) {
            *outError = "Full name cannot be empty.";
        }
        return false;
    }
    if (cleanSecQ.empty() || cleanSecA.empty()) {
        if (outError != nullptr) {
            *outError = "Security question and answer are required for password recovery.";
        }
        return false;
    }

    // O(1) average uniqueness check via Hash Map
    if (usernameExists(cleanUsername)) {
        if (outError != nullptr) {
            *outError = "Username '" + cleanUsername + "' is already taken.";
        }
        return false;
    }

    User newUser(nextUserId_++,
                 cleanUsername,
                 password,
                 cleanFullName,
                 cleanEmail,
                 cleanSecQ,
                 cleanSecA,
                 role,
                 UserStatus::ACTIVE,
                 role == UserRole::ADMIN, // Admins are auto-verified
                 100.0);

    int bucketIdx = hashUsername(cleanUsername);
    UserHashNode* node = new UserHashNode(newUser);
    node->next = buckets_[bucketIdx];
    buckets_[bucketIdx] = node;
    userCount_++;

    if (outCreatedUser != nullptr) {
        *outCreatedUser = newUser;
    }
    return true;
}

bool UserManager::insertLoadedUser(const User& user) {
    if (user.userId <= 0 || trimWhitespace(user.username).empty()) {
        return false;
    }
    if (usernameExists(user.username) || findById(user.userId) != nullptr) {
        return false;
    }

    int bucketIdx = hashUsername(user.username);
    UserHashNode* node = new UserHashNode(user);
    node->next = buckets_[bucketIdx];
    buckets_[bucketIdx] = node;
    userCount_++;

    if (user.userId >= nextUserId_) {
        nextUserId_ = user.userId + 1;
    }
    return true;
}

User* UserManager::login(const string& username,
                         const string& password,
                         string* outError) {
    User* user = findByUsername(username);
    if (user == nullptr) {
        if (outError != nullptr) {
            *outError = "Account not found for username '" + trimWhitespace(username) + "'.";
        }
        return nullptr;
    }

    if (user->password != password) {
        if (outError != nullptr) {
            *outError = "Incorrect password.";
        }
        return nullptr;
    }

    if (user->status == UserStatus::SUSPENDED) {
        if (outError != nullptr) {
            *outError = "This account has been suspended by an Administrator.";
        }
        return nullptr;
    }

    return user;
}

bool UserManager::getSecurityQuestion(const string& username,
                                      string& outQuestion) const {
    const User* user = findByUsername(username);
    if (user == nullptr) {
        return false;
    }
    outQuestion = user->securityQuestion;
    return true;
}

bool UserManager::recoverPassword(const string& username,
                                  const string& securityAnswer,
                                  const string& newPassword,
                                  string* outError) {
    User* user = findByUsername(username);
    if (user == nullptr) {
        if (outError != nullptr) {
            *outError = "User not found.";
        }
        return false;
    }

    if (normalizeText(user->securityAnswer) != normalizeText(securityAnswer)) {
        if (outError != nullptr) {
            *outError = "Security answer does not match.";
        }
        return false;
    }

    if (newPassword.length() < 4) {
        if (outError != nullptr) {
            *outError = "New password must be at least 4 characters long.";
        }
        return false;
    }

    user->password = newPassword;
    return true;
}

// ============================================================================
// Fast Lookups
// ============================================================================

User* UserManager::findByUsername(const string& username) {
    string target = normalizeUsername(username);
    if (target.empty()) {
        return nullptr;
    }

    int bucketIdx = hashUsername(target);
    UserHashNode* current = buckets_[bucketIdx];
    while (current != nullptr) {
        if (normalizeUsername(current->data.username) == target) {
            return &current->data;
        }
        current = current->next;
    }
    return nullptr;
}

const User* UserManager::findByUsername(const string& username) const {
    string target = normalizeUsername(username);
    if (target.empty()) {
        return nullptr;
    }

    int bucketIdx = hashUsername(target);
    const UserHashNode* current = buckets_[bucketIdx];
    while (current != nullptr) {
        if (normalizeUsername(current->data.username) == target) {
            return &current->data;
        }
        current = current->next;
    }
    return nullptr;
}

User* UserManager::findById(int userId) {
    if (userId <= 0) {
        return nullptr;
    }
    for (int i = 0; i < bucketCount_; i++) {
        UserHashNode* current = buckets_[i];
        while (current != nullptr) {
            if (current->data.userId == userId) {
                return &current->data;
            }
            current = current->next;
        }
    }
    return nullptr;
}

const User* UserManager::findById(int userId) const {
    if (userId <= 0) {
        return nullptr;
    }
    for (int i = 0; i < bucketCount_; i++) {
        const UserHashNode* current = buckets_[i];
        while (current != nullptr) {
            if (current->data.userId == userId) {
                return &current->data;
            }
            current = current->next;
        }
    }
    return nullptr;
}

bool UserManager::usernameExists(const string& username) const {
    return findByUsername(username) != nullptr;
}

// ============================================================================
// Admin User Management & Trust Score Updates
// ============================================================================

bool UserManager::verifyUser(int userId) {
    User* user = findById(userId);
    if (user == nullptr) {
        return false;
    }
    user->isVerified = true;
    return true;
}

bool UserManager::suspendUser(int userId) {
    User* user = findById(userId);
    if (user == nullptr || user->role == UserRole::ADMIN) {
        return false; // Administrators cannot be suspended
    }
    user->status = UserStatus::SUSPENDED;
    return true;
}

bool UserManager::activateUser(int userId) {
    User* user = findById(userId);
    if (user == nullptr) {
        return false;
    }
    user->status = UserStatus::ACTIVE;
    return true;
}

bool UserManager::deleteUser(int userId, string* outError) {
    if (userId <= 0) {
        if (outError != nullptr) {
            *outError = "Invalid user ID.";
        }
        return false;
    }

    // Count total admins so the last remaining Admin cannot be deleted
    int adminCount = 0;
    for (int i = 0; i < bucketCount_; i++) {
        UserHashNode* cur = buckets_[i];
        while (cur != nullptr) {
            if (cur->data.role == UserRole::ADMIN) {
                adminCount++;
            }
            cur = cur->next;
        }
    }

    for (int i = 0; i < bucketCount_; i++) {
        UserHashNode* prev = nullptr;
        UserHashNode* current = buckets_[i];

        while (current != nullptr) {
            if (current->data.userId == userId) {
                if (current->data.role == UserRole::ADMIN &&
                    (adminCount <= 1 || normalizeUsername(current->data.username) == "admin")) {
                    if (outError != nullptr) {
                        *outError = "Cannot delete the primary administrator account.";
                    }
                    return false;
                }

                // Unlink node from singly linked bucket chain
                if (prev == nullptr) {
                    buckets_[i] = current->next;
                } else {
                    prev->next = current->next;
                }
                delete current;
                userCount_--;
                return true;
            }
            prev = current;
            current = current->next;
        }
    }

    if (outError != nullptr) {
        *outError = "User ID not found.";
    }
    return false;
}

bool UserManager::updateTrustScore(int userId, double newTrustScore) {
    User* user = findById(userId);
    if (user == nullptr) {
        return false;
    }
    if (newTrustScore < 0.0) {
        newTrustScore = 0.0;
    } else if (newTrustScore > 100.0) {
        newTrustScore = 100.0;
    }
    user->trustScore = newTrustScore;
    return true;
}

// ============================================================================
// Metadata & Persistence Exports
// ============================================================================

int UserManager::getUserCount() const {
    return userCount_;
}

int UserManager::getNextUserId() const {
    return nextUserId_;
}

int UserManager::exportAllUsers(User*& outUsers) const {
    if (userCount_ <= 0) {
        outUsers = nullptr;
        return 0;
    }

    outUsers = new User[userCount_];
    int writeIdx = 0;
    for (int i = 0; i < bucketCount_; i++) {
        const UserHashNode* current = buckets_[i];
        while (current != nullptr && writeIdx < userCount_) {
            outUsers[writeIdx++] = current->data;
            current = current->next;
        }
    }

    // In-place Insertion Sort by ascending userId so reports & users.txt stay ordered
    for (int i = 1; i < writeIdx; i++) {
        User key = outUsers[i];
        int j = i - 1;
        while (j >= 0 && outUsers[j].userId > key.userId) {
            outUsers[j + 1] = outUsers[j];
            j--;
        }
        outUsers[j + 1] = key;
    }

    return writeIdx;
}
