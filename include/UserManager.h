#ifndef USER_MANAGER_H
#define USER_MANAGER_H

#include "Models.h"
#include <string>

struct UserHashNode {
    User data;
    UserHashNode* next;

    explicit UserHashNode(const User& user)
        : data(user), next(nullptr) {}
};

// Hash table storing user accounts by username (separate chaining).
class UserManager {
public:
    static const int DEFAULT_BUCKET_COUNT = 101;

private:
    UserHashNode** buckets_;
    int bucketCount_;
    int userCount_;
    int nextUserId_;

    int hashUsername(const std::string& username) const;
    std::string normalizeUsername(const std::string& username) const;

public:
    explicit UserManager(int bucketCount = DEFAULT_BUCKET_COUNT);
    ~UserManager();

    UserManager(const UserManager&) = delete;
    UserManager& operator=(const UserManager&) = delete;

    void clear();

    // Creates a default admin account if none exists.
    void ensureDefaultAdmin();

    bool registerUser(const std::string& username,
                      const std::string& password,
                      const std::string& fullName,
                      const std::string& email,
                      const std::string& securityQuestion,
                      const std::string& securityAnswer,
                      UserRole role,
                      User* outCreatedUser = nullptr,
                      std::string* outError = nullptr);

    bool insertLoadedUser(const User& user);

    User* login(const std::string& username,
                const std::string& password,
                std::string* outError = nullptr);

    bool getSecurityQuestion(const std::string& username,
                             std::string& outQuestion) const;

    bool recoverPassword(const std::string& username,
                         const std::string& securityAnswer,
                         const std::string& newPassword,
                         std::string* outError = nullptr);

    User* findByUsername(const std::string& username);
    const User* findByUsername(const std::string& username) const;

    User* findById(int userId);
    const User* findById(int userId) const;

    bool usernameExists(const std::string& username) const;

    bool verifyUser(int userId);
    bool suspendUser(int userId);
    bool activateUser(int userId);
    bool deleteUser(int userId, std::string* outError = nullptr);
    bool updateTrustScore(int userId, double newTrustScore);

    int getUserCount() const;
    int getNextUserId() const;

    // Allocates outUsers; caller must free with delete[].
    int exportAllUsers(User*& outUsers) const;
};

#endif
