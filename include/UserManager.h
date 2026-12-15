#ifndef USER_MANAGER_H
#define USER_MANAGER_H

// ============================================================================
// File: include/UserManager.h
// Project: Online Auction Management System (CS-222 DSA Semester Project)
// Feature: Feature 1 — User Registration, Login & Role Management
// DSA Concepts:
//   1. Custom Hash Map with Separate Chaining (O(1) average lookup/insert)
//   2. Classes with Nodes (UserHashNode singly linked list per hash bucket)
// ============================================================================

#include "Models.h"
#include <string>

// Singly Linked List Node stored inside each Hash Map bucket (Separate Chaining)
struct UserHashNode {
    User data;
    UserHashNode* next;

    explicit UserHashNode(const User& user)
        : data(user), next(nullptr) {}
};

class UserManager {
public:
    static const int DEFAULT_BUCKET_COUNT = 101; // Prime size minimizes collisions

private:
    UserHashNode** buckets_; // Array of bucket head pointers (Hash Table)
    int bucketCount_;        // Number of hash buckets
    int userCount_;          // Total registered users currently stored
    int nextUserId_;         // Auto-incrementing unique User ID generator

    // Polynomial rolling hash over normalized username.
    // Time Complexity: O(L), where L = username.length()
    int hashUsername(const std::string& username) const;

    // Lowercases and trims username for consistent case-insensitive hashing.
    // Time Complexity: O(L)
    std::string normalizeUsername(const std::string& username) const;

public:
    // Allocates hash table buckets. Time Complexity: O(B), B = bucketCount
    explicit UserManager(int bucketCount = DEFAULT_BUCKET_COUNT);

    // Frees all UserHashNode chains and bucket array. Time Complexity: O(N + B)
    ~UserManager();

    // Prevent accidental shallow copying of raw heap pointers (Rule of Three)
    UserManager(const UserManager&) = delete;
    UserManager& operator=(const UserManager&) = delete;

    // Clears all users and resets counters. Time Complexity: O(N + B)
    void clear();

    // Guarantees at least one default Admin account exists on first startup.
    // Time Complexity: O(1) average
    void ensureDefaultAdmin();

    // --- Registration, Login & Password Recovery (Req 1.1, 1.2, 2.1, 3.1) ---

    // Validates unique username via Hash Map and inserts new User node.
    // Time Complexity: O(1) average, O(N) worst-case chain
    bool registerUser(const std::string& username,
                      const std::string& password,
                      const std::string& fullName,
                      const std::string& email,
                      const std::string& securityQuestion,
                      const std::string& securityAnswer,
                      UserRole role,
                      User* outCreatedUser = nullptr,
                      std::string* outError = nullptr);

    // Inserts a user loaded from data/users.txt, preserving its userId and
    // advancing nextUserId_. Time Complexity: O(1) average
    bool insertLoadedUser(const User& user);

    // Authenticates credentials via O(1) average Hash Map lookup.
    // Rejects SUSPENDED accounts. Returns pointer to stored User or nullptr.
    // Time Complexity: O(1) average
    User* login(const std::string& username,
                const std::string& password,
                std::string* outError = nullptr);

    // Retrieves registered security question for password recovery (Req 1.2).
    // Time Complexity: O(1) average
    bool getSecurityQuestion(const std::string& username,
                             std::string& outQuestion) const;

    // Verifies security answer and updates stored password (Breakdown 1.4).
    // Time Complexity: O(1) average
    bool recoverPassword(const std::string& username,
                         const std::string& securityAnswer,
                         const std::string& newPassword,
                         std::string* outError = nullptr);

    // --- Fast Lookups ---

    // O(1) average lookup by username via Hash Map.
    User* findByUsername(const std::string& username);
    const User* findByUsername(const std::string& username) const;

    // Scans hash buckets by numeric userId. Time Complexity: O(N + B)
    User* findById(int userId);
    const User* findById(int userId) const;

    // Checks whether username is already taken. Time Complexity: O(1) average
    bool usernameExists(const std::string& username) const;

    // --- Admin User Management & Trust Score Updates (Req 3.2 & Feature 7) ---

    // Marks a user account as verified by Admin. Time Complexity: O(N + B)
    bool verifyUser(int userId);

    // Suspends a user account (prevents login). Time Complexity: O(N + B)
    bool suspendUser(int userId);

    // Reactivates a suspended user account. Time Complexity: O(N + B)
    bool activateUser(int userId);

    // Deletes a user node from its hash chain (protects default admin).
    // Time Complexity: O(N + B) by ID
    bool deleteUser(int userId, std::string* outError = nullptr);

    // Updates a seller's computed trust score from TrustGraph (Feature 7).
    // Time Complexity: O(N + B)
    bool updateTrustScore(int userId, double newTrustScore);

    // --- Reporting & Persistence Exports ---

    // Returns total registered user count. Time Complexity: O(1)
    int getUserCount() const;

    // Returns the next ID to be assigned. Time Complexity: O(1)
    int getNextUserId() const;

    // Copies all users into a newly allocated array (caller must `delete[] outUsers`).
    // Returns number of exported users. Time Complexity: O(N + B)
    int exportAllUsers(User*& outUsers) const;
};

#endif // USER_MANAGER_H
