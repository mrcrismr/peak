#include <iostream>
#include <memory>
#include <vector>
#include <string>
#include <algorithm>

// 前向声明
class User;

// 帖子类
class Post {
public:
    Post(int id, const std::string& content) 
        : id_(id), content_(content) {
        std::cout << "Post " << id_ << " 被创建: \"" << content_ << "\"\n";
    }
    
    ~Post() {
        std::cout << "Post " << id_ << " 被销毁\n";
    }
    
    void display() const {
        std::cout << "帖子 #" << id_ << ": " << content_ << std::endl;
    }
    
    int getId() const { return id_; }
    std::string getContent() const { return content_; }

private:
    int id_;
    std::string content_;
};

// 用户类
class User : public std::enable_shared_from_this<User> {
public:
    User(const std::string& name, int age) 
        : name_(name), age_(age), id_(++userCount) {
        std::cout << "用户 " << name_ << " (ID:" << id_ << ") 被创建\n";
    }
    
    ~User() {
        std::cout << "用户 " << name_ << " (ID:" << id_ << ") 被销毁\n";
    }
    
    // 创建帖子（使用 unique_ptr）
    void createPost(const std::string& content) {
        auto newPost = std::make_unique<Post>(++postCount, content);
        std::cout << name_ << " 创建了新帖子\n";
        posts_.push_back(std::move(newPost)); // 转移所有权到vector
    }
    
    // 添加好友（使用 shared_ptr）
    void addFriend(std::shared_ptr<User> friendUser) {
        // 检查是否已经是好友
        auto it = std::find_if(friends_.begin(), friends_.end(),
            [&friendUser](const std::weak_ptr<User>& wp) {
                if (auto sp = wp.lock()) {
                    return sp == friendUser;
                }
                return false;
            });
        
        if (it == friends_.end()) {
            friends_.push_back(friendUser); // 弱引用，不增加引用计数
            std::cout << name_ << " 和 " << friendUser->name_ << " 成为好友\n";
            
            // 互相加好友
            if (auto self = shared_from_this()) {
                friendUser->addFriend(self);
            }
        }
    }
    
    // 显示用户信息
    void displayInfo() const {
        std::cout << "\n=== 用户信息 ===\n";
        std::cout << "姓名: " << name_ << "\n";
        std::cout << "年龄: " << age_ << "\n";
        std::cout << "ID: " << id_ << "\n";
        
        // 显示帖子
        std::cout << "帖子数量: " << posts_.size() << "\n";
        for (const auto& post : posts_) {
            post->display();
        }
        
        // 显示好友（需要锁定 weak_ptr）
        std::cout << "好友列表:\n";
        int friendCount = 0;
        for (const auto& weakFriend : friends_) {
            if (auto friendPtr = weakFriend.lock()) {
                std::cout << "  - " << friendPtr->name_ << "\n";
                friendCount++;
            }
        }
        std::cout << "有效好友: " << friendCount << "/" << friends_.size() << "\n";
    }
    
    // 点赞帖子（接收 shared_ptr）
    void likePost(std::shared_ptr<Post> post) {
        std::cout << name_ << " 点赞了帖子 #" << post->getId() << std::endl;
        likedPosts_.push_back(post);
    }
    
    std::string getName() const { return name_; }
    int getId() const { return id_; }

private:
    static int userCount;
    static int postCount;
    
    std::string name_;
    int age_;
    int id_;
    
    // unique_ptr：用户拥有帖子的独占所有权
    std::vector<std::unique_ptr<Post>> posts_;
    
    // weak_ptr：好友关系，避免循环引用
    std::vector<std::weak_ptr<User>> friends_;
    
    // shared_ptr：多个用户可以点赞同一个帖子
    std::vector<std::shared_ptr<Post>> likedPosts_;
};

// 静态成员初始化
int User::userCount = 0;
int User::postCount = 0;

// 社交网络管理类
class SocialNetwork {
public:
    // 创建用户（返回 shared_ptr）
    std::shared_ptr<User> createUser(const std::string& name, int age) {
        auto user = std::make_shared<User>(name, age);
        users_.push_back(user);
        return user;
    }
    
    // 查找用户
    std::shared_ptr<User> findUser(const std::string& name) {
        for (const auto& user : users_) {
            if (user->getName() == name) {
                return user;
            }
        }
        return nullptr;
    }
    
    // 显示所有用户
    void displayAllUsers() {
        std::cout << "\n*** 社交网络统计 ***\n";
        std::cout << "总用户数: " << users_.size() << std::endl;
        for (const auto& user : users_) {
            user->displayInfo();
        }
    }

private:
    std::vector<std::shared_ptr<User>> users_;
};

// 演示函数：展示智能指针的各种用法
void demonstrateSmartPointers() {
    std::cout << "=== 开始智能指针演示 ===\n\n";
    
    SocialNetwork network;
    
    // 1. 创建用户（shared_ptr）
    std::cout << "--- 创建用户 ---\n";
    auto alice = network.createUser("Alice", 25);
    auto bob = network.createUser("Bob", 30);
    auto charlie = network.createUser("Charlie", 28);
    
    // 2. 创建帖子（unique_ptr）
    std::cout << "\n--- 创建帖子 ---\n";
    alice->createPost("今天天气真好！");
    alice->createPost("学习C++智能指针很有趣！");
    bob->createPost("我刚完成了一个项目！");
    charlie->createPost("C++17的新特性太棒了！");
    
    // 3. 建立好友关系（weak_ptr解决循环引用）
    std::cout << "\n--- 建立好友关系 ---\n";
    alice->addFriend(bob);
    alice->addFriend(charlie);
    bob->addFriend(charlie);
    
    // 4. 创建共享帖子（shared_ptr）
    std::cout << "\n--- 共享帖子 ---\n";
    auto sharedPost = std::make_shared<Post>(100, "这是一个被多人点赞的热门帖子！");
    
    alice->likePost(sharedPost);
    bob->likePost(sharedPost);
    charlie->likePost(sharedPost);
    
    // 5. 演示 unique_ptr 的所有权转移
    std::cout << "\n--- unique_ptr 所有权转移 ---\n";
    {
        auto uniquePost = std::make_unique<Post>(200, "这个帖子将会被转移所有权");
        std::cout << "转移前: ";
        uniquePost->display();
        
        // 转移所有权
        auto newOwner = std::move(uniquePost);
        std::cout << "转移后: ";
        if (newOwner) {
            newOwner->display();
        }
        // uniquePost 现在为空
        if (!uniquePost) {
            std::cout << "原指针已变为空\n";
        }
    } // newOwner 离开作用域，帖子被自动销毁
    
    // 6. 显示最终状态
    std::cout << "\n--- 最终状态 ---\n";
    network.displayAllUsers();
    
    // 7. 演示引用计数
    std::cout << "\n--- 引用计数演示 ---\n";
    std::cout << "Alice 的引用计数（至少）: " << alice.use_count() << std::endl;
    
    {
        auto aliceCopy = alice; // 引用计数增加
        std::cout << "创建副本后 Alice 的引用计数: " << alice.use_count() << std::endl;
    } // aliceCopy 离开作用域，引用计数减少
    
    std::cout << "副本销毁后 Alice 的引用计数: " << alice.use_count() << std::endl;
    
    std::cout << "\n=== 演示结束，开始自动清理 ===\n";
} // 所有智能指针离开作用域，资源被自动释放

int main() {
    demonstrateSmartPointers();
    
    std::cout << "\n=== main函数结束，程序退出 ===\n";
    return 0;
}