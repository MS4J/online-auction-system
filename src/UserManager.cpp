#ifndef USER_MANAGER_CPP
#define USER_MANAGER_CPP

#include "Models.cpp"

class UserManager {
public:
    User users[MAX];
    int count;
    int nextId;

    UserManager() { count = 0; nextId = 1; }

    User* findById(int id) {
        for (int i = 0; i < count; i++) {
            if (users[i].id == id) return &users[i];
        }
        return NULL;
    }

    User* findByName(string name) {
        string target = toLowerStr(name);
        for (int i = 0; i < count; i++) {
            if (toLowerStr(users[i].username) == target) return &users[i];
        }
        return NULL;
    }

    bool registerUser(string username, string password, string fullName, UserRole role) {
        if (count >= MAX || username.length() < 3 || password.length() < 4) return false;
        if (findByName(username) != NULL) return false;

        User u;
        u.id = nextId++;
        u.username = username;
        u.password = password;
        u.fullName = fullName;
        u.role = role;
        u.status = USER_ACTIVE;
        u.verified = (role == ROLE_ADMIN);
        users[count++] = u;
        return true;
    }

    User* login(string username, string password) {
        User* u = findByName(username);
        if (u == NULL || u->password != password || u->status == USER_SUSPENDED) return NULL;
        return u;
    }

    bool deleteUser(int id) {
        for (int i = 0; i < count; i++) {
            if (users[i].id == id && users[i].role != ROLE_ADMIN) {
                for (int j = i; j < count - 1; j++) users[j] = users[j + 1];
                count--;
                return true;
            }
        }
        return false;
    }
};

#endif
