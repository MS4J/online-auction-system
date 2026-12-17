#ifndef USER_MANAGER_H
#define USER_MANAGER_H

#include "Models.h"
#include <string>

struct UserHashNode {
    User data;
    UserHashNode* next;

    UserHashNode(const User& user) : data(user), next(nullptr) {}
};

// Hash Map (separate chaining): stores user accounts for O(1) average lookup.
class UserManager {
private:
    static const int BUCKET_COUNT = 101;
    UserHashNode* buckets_[BUCKET_COUNT];
    int userCount_;
    int nextUserId_;

    int hashUsername(const std::string& username) const;
    UserHashNode* findNodeByUsername(const std::string& username) const;
    UserHashNode* findNodeById(int userId) const;

public:
    UserManager();
    ~UserManager();

    void clear();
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
    User* login(const std::string& username, const std::string& password, std::string* outError = nullptr);
    bool getSecurityQuestion(const std::string& username, std::string& outQuestion) const;
    bool recoverPassword(const std::string& username,
                         const std::string& securityAnswer,
                         const std::string& newPassword,
                         std::string* outError = nullptr);

    User* findByUsername(const std::string& username) const;
    User* findById(int userId) const;
    bool usernameExists(const std::string& username) const;

    bool verifyUser(int userId);
    bool suspendUser(int userId);
    bool activateUser(int userId);
    bool deleteUser(int userId, std::string* outError = nullptr);
    bool updateTrustScore(int userId, double newTrustScore);

    int getUserCount() const { return userCount_; }
    int exportAllUsers(User*& outUsers) const;
};

#endif
