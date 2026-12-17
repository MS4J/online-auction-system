#ifndef USER_MANAGER_CPP
#define USER_MANAGER_CPP

#include "Models.cpp"

// Dynamic array-based user manager for accounts, login, and role management.
class UserManager {
private:
    User* users_;
    int userCount_;
    int capacity_;
    int nextUserId_;

    void appendUser(const User& user) {
        if (userCount_ >= capacity_) growArray(users_, userCount_, capacity_);
        users_[userCount_++] = user;
    }

public:
    UserManager() : userCount_(0), capacity_(32), nextUserId_(1) {
        users_ = new User[capacity_];
    }

    ~UserManager() { delete[] users_; }

    void clear() {
        userCount_ = 0;
        nextUserId_ = 1;
    }

    void ensureDefaultAdmin() {
        for (int i = 0; i < userCount_; i++) {
            if (users_[i].role == UserRole::ADMIN) return;
        }
        registerUser("admin", "admin123", "System Administrator", "admin@giki.edu.pk",
                     "Institute short name?", "GIKI", UserRole::ADMIN);
    }

    bool registerUser(const string& username, const string& password, const string& fullName,
                      const string& email, const string& securityQuestion,
                      const string& securityAnswer, UserRole role,
                      User* outCreatedUser = nullptr, string* outError = nullptr) {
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
        appendUser(user);
        if (outCreatedUser) *outCreatedUser = user;
        return true;
    }

    bool insertLoadedUser(const User& user) {
        if (user.userId <= 0 || trimText(user.username).empty()) return false;
        if (usernameExists(user.username) || findById(user.userId)) return false;

        appendUser(user);
        if (user.userId >= nextUserId_) nextUserId_ = user.userId + 1;
        return true;
    }

    User* login(const string& username, const string& password, string* outError = nullptr) {
        User* user = findByUsername(username);
        if (!user) return failMsg(outError, "Account not found for username '" + trimText(username) + "'."), nullptr;
        if (user->password != password) return failMsg(outError, "Incorrect password."), nullptr;
        if (user->status == UserStatus::SUSPENDED)
            return failMsg(outError, "This account has been suspended by an Administrator."), nullptr;
        return user;
    }

    bool getSecurityQuestion(const string& username, string& outQuestion) const {
        User* user = findByUsername(username);
        if (!user) return false;
        outQuestion = user->securityQuestion;
        return true;
    }

    bool recoverPassword(const string& username, const string& securityAnswer,
                         const string& newPassword, string* outError = nullptr) {
        User* user = findByUsername(username);
        if (!user) return failMsg(outError, "User not found.");
        if (toLowerText(user->securityAnswer) != toLowerText(securityAnswer))
            return failMsg(outError, "Security answer does not match.");
        if (newPassword.length() < 4) return failMsg(outError, "New password must be at least 4 characters long.");

        user->password = newPassword;
        return true;
    }

    User* findByUsername(const string& username) const {
        string target = toLowerText(username);
        if (target.empty()) return nullptr;
        for (int i = 0; i < userCount_; i++) {
            if (toLowerText(users_[i].username) == target) return &users_[i];
        }
        return nullptr;
    }

    User* findById(int userId) const {
        if (userId <= 0) return nullptr;
        for (int i = 0; i < userCount_; i++) {
            if (users_[i].userId == userId) return &users_[i];
        }
        return nullptr;
    }

    bool usernameExists(const string& username) const {
        return findByUsername(username) != nullptr;
    }

    bool verifyUser(int userId) {
        User* user = findById(userId);
        if (!user) return false;
        user->isVerified = true;
        return true;
    }

    bool suspendUser(int userId) {
        User* user = findById(userId);
        if (!user || user->role == UserRole::ADMIN) return false;
        user->status = UserStatus::SUSPENDED;
        return true;
    }

    bool activateUser(int userId) {
        User* user = findById(userId);
        if (!user) return false;
        user->status = UserStatus::ACTIVE;
        return true;
    }

    bool deleteUser(int userId, string* outError = nullptr) {
        int adminCount = 0;
        for (int i = 0; i < userCount_; i++) {
            if (users_[i].role == UserRole::ADMIN) adminCount++;
        }

        for (int i = 0; i < userCount_; i++) {
            if (users_[i].userId == userId) {
                if (users_[i].role == UserRole::ADMIN &&
                    (adminCount <= 1 || toLowerText(users_[i].username) == "admin")) {
                    return failMsg(outError, "Cannot delete the primary administrator account.");
                }
                for (int j = i; j < userCount_ - 1; j++) users_[j] = users_[j + 1];
                userCount_--;
                return true;
            }
        }
        return failMsg(outError, "User ID not found.");
    }

    bool updateTrustScore(int userId, double newTrustScore) {
        User* user = findById(userId);
        if (!user) return false;
        if (newTrustScore < 0.0) newTrustScore = 0.0;
        if (newTrustScore > 100.0) newTrustScore = 100.0;
        user->trustScore = newTrustScore;
        return true;
    }

    int getUserCount() const { return userCount_; }

    int exportAllUsers(User*& outUsers) const {
        if (userCount_ <= 0) {
            outUsers = nullptr;
            return 0;
        }
        outUsers = new User[userCount_];
        for (int i = 0; i < userCount_; i++) outUsers[i] = users_[i];

        // Insertion sort by userId for clean saving and reports.
        for (int i = 1; i < userCount_; i++) {
            User key = outUsers[i];
            int j = i - 1;
            while (j >= 0 && outUsers[j].userId > key.userId) {
                outUsers[j + 1] = outUsers[j];
                j--;
            }
            outUsers[j + 1] = key;
        }
        return userCount_;
    }
};

#endif
