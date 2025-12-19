#include <functional>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <limits>
#include <fstream>

using namespace std;

// 方剂结构体
struct Prescription {
    string name;      // 方剂名称
    int weight;       // 权重/频次
    Prescription* next; // 指向下一个方剂的指针

    Prescription(string n, int w) : name(n), weight(w), next(nullptr) {}
};

// AVL树节点结构体
struct AVLNode {
    string syndrome;   // 证候字符串
    Prescription* head; // 方剂链表头指针
    AVLNode* left;     // 左子节点
    AVLNode* right;    // 右子节点
    int height;        // 节点高度

    AVLNode(string s) : syndrome(s), head(nullptr), left(nullptr), right(nullptr), height(1) {}
};

// AVL树类
class AVLTree {
private:
    AVLNode* root;

    // 获取节点高度
    int getHeight(AVLNode* node);

    // 获取平衡因子
    int getBalance(AVLNode* node);

    // 右旋转
    AVLNode* rightRotate(AVLNode* y);

    // 左旋转
    AVLNode* leftRotate(AVLNode* x);

    // 插入节点
    AVLNode* insertNode(AVLNode* node, string syndrome);

    // 查找节点
    AVLNode* searchNode(AVLNode* node, string syndrome);

    // 前缀匹配辅助函数
    void prefixMatchHelper(AVLNode* node, string prefix, vector<AVLNode*>& results);

    // 销毁节点
    void destroyNode(AVLNode* node);

    // 合并方剂链表
    void mergePrescriptions(Prescription*& head1, Prescription* head2);

    // 排序方剂链表（按权重降序）
    void sortPrescriptions(Prescription*& head);

    // 将链表转换为向量
    static void listToVector(Prescription* head, vector<Prescription>& vec);

    // 将向量转换为方剂链表
    Prescription* vectorToPrescriptionList(const vector<Prescription>& prescriptions);

public:
    AVLTree();
    ~AVLTree();

    // 插入证候和方剂
    void insert(string syndrome, vector<Prescription> prescriptions);

    // 查找证候
    AVLNode* search(string syndrome);

    // 前缀匹配
    vector<AVLNode*> prefixMatch(string prefix);

    // 获取Top-k方剂
    vector<Prescription> getTopK(AVLNode* node, int k);

    // 获取所有方剂（按权重降序）
    vector<Prescription> getAllPrescriptions(AVLNode* node);

    // 将方剂链表转换为向量
    static vector<Prescription> prescriptionListToVector(Prescription* head);

    // 批量插入证候和方剂
    void batchInsert(const vector<pair<string, vector<Prescription>>>& data);

    // 从文件导入证候和方剂
    bool importFromFile(const string& filename);

    // 导出证候和方剂到文件
    bool exportToFile(const string& filename);

    // 显示所有证候和方剂
    void showAll();
};

// AVLTree 构造函数
AVLTree::AVLTree() : root(nullptr) {}

// AVLTree 析构函数
AVLTree::~AVLTree() {
    destroyNode(root);
}

// 获取节点高度
int AVLTree::getHeight(AVLNode* node) {
    if (node == nullptr) {
        return 0;
    }
    return node->height;
}

// 获取平衡因子
int AVLTree::getBalance(AVLNode* node) {
    if (node == nullptr) {
        return 0;
    }
    return getHeight(node->left) - getHeight(node->right);
}

// 右旋转
AVLNode* AVLTree::rightRotate(AVLNode* y) {
    AVLNode* x = y->left;
    AVLNode* T2 = x->right;

    // 执行旋转
    x->right = y;
    y->left = T2;

    // 更新高度
    y->height = max(getHeight(y->left), getHeight(y->right)) + 1;
    x->height = max(getHeight(x->left), getHeight(x->right)) + 1;

    // 返回新的根节点
    return x;
}

// 左旋转
AVLNode* AVLTree::leftRotate(AVLNode* x) {
    AVLNode* y = x->right;
    AVLNode* T2 = y->left;

    // 执行旋转
    y->left = x;
    x->right = T2;

    // 更新高度
    x->height = max(getHeight(x->left), getHeight(x->right)) + 1;
    y->height = max(getHeight(y->left), getHeight(y->right)) + 1;

    // 返回新的根节点
    return y;
}

// 插入节点
AVLNode* AVLTree::insertNode(AVLNode* node, string syndrome) {
    // 1. 执行标准BST插入
    if (node == nullptr) {
        return new AVLNode(syndrome);
    }

    if (syndrome < node->syndrome) {
        node->left = insertNode(node->left, syndrome);
    }
    else if (syndrome > node->syndrome) {
        node->right = insertNode(node->right, syndrome);
    }
    else {
        // 证候已存在，无需插入新节点
        return node;
    }

    // 2. 更新节点高度
    node->height = 1 + max(getHeight(node->left), getHeight(node->right));

    // 3. 获取平衡因子
    int balance = getBalance(node);

    // 4. 如果节点失衡，进行旋转处理

    // 左左情况（LL）
    if (balance > 1 && syndrome < node->left->syndrome) {
        return rightRotate(node);
    }

    // 右右情况（RR）
    if (balance < -1 && syndrome > node->right->syndrome) {
        return leftRotate(node);
    }

    // 左右情况（LR）
    if (balance > 1 && syndrome > node->left->syndrome) {
        node->left = leftRotate(node->left);
        return rightRotate(node);
    }

    // 右左情况（RL）
    if (balance < -1 && syndrome < node->right->syndrome) {
        node->right = rightRotate(node->right);
        return leftRotate(node);
    }

    // 返回未修改的节点指针
    return node;
}

// 查找节点
AVLNode* AVLTree::searchNode(AVLNode* node, string syndrome) {
    if (node == nullptr || node->syndrome == syndrome) {
        return node;
    }

    if (syndrome < node->syndrome) {
        return searchNode(node->left, syndrome);
    }
    else {
        return searchNode(node->right, syndrome);
    }
}

// 前缀匹配辅助函数
void AVLTree::prefixMatchHelper(AVLNode* node, string prefix, vector<AVLNode*>& results) {
    if (node == nullptr) {
        return;
    }

    // 检查当前节点是否匹配前缀
    if (node->syndrome.substr(0, prefix.length()) == prefix) {
        results.push_back(node);
    }

    // 如果前缀小于当前节点的证候，继续搜索左子树
    if (prefix < node->syndrome.substr(0, prefix.length())) {
        prefixMatchHelper(node->left, prefix, results);
    }

    // 如果前缀大于等于当前节点的证候，继续搜索右子树
    if (prefix >= node->syndrome.substr(0, prefix.length())) {
        prefixMatchHelper(node->right, prefix, results);
    }
}

// 销毁节点
void AVLTree::destroyNode(AVLNode* node) {
    if (node != nullptr) {
        destroyNode(node->left);
        destroyNode(node->right);

        // 销毁方剂链表
        Prescription* current = node->head;
        while (current != nullptr) {
            Prescription* temp = current;
            current = current->next;
            delete temp;
        }

        delete node;
    }
}

// 将链表转换为向量
void AVLTree::listToVector(Prescription* head, vector<Prescription>& vec) {
    Prescription* current = head;
    while (current != nullptr) {
        vec.push_back(*current);
        current = current->next;
    }
}

// 将向量转换为方剂链表
Prescription* AVLTree::vectorToPrescriptionList(const vector<Prescription>& prescriptions) {
    if (prescriptions.empty()) {
        return nullptr;
    }

    Prescription* head = new Prescription(prescriptions[0].name, prescriptions[0].weight);
    Prescription* tail = head;

    for (size_t i = 1; i < prescriptions.size(); ++i) {
        tail->next = new Prescription(prescriptions[i].name, prescriptions[i].weight);
        tail = tail->next;
    }

    return head;
}

// 排序方剂链表（按权重降序）
void AVLTree::sortPrescriptions(Prescription*& head) {
    if (head == nullptr || head->next == nullptr) {
        return;
    }

    // 将链表转换为向量
    vector<Prescription> vec;
    listToVector(head, vec);

    // 按权重降序排序
    sort(vec.begin(), vec.end(), [](const Prescription& a, const Prescription& b) {
        return a.weight > b.weight;
        });

    // 重新构建链表
    head = new Prescription(vec[0].name, vec[0].weight);
    Prescription* current = head;
    for (size_t i = 1; i < vec.size(); ++i) {
        current->next = new Prescription(vec[i].name, vec[i].weight);
        current = current->next;
    }
}

// 合并方剂链表
void AVLTree::mergePrescriptions(Prescription*& head1, Prescription* head2) {
    if (head1 == nullptr) {
        head1 = head2;
        return;
    }
    if (head2 == nullptr) {
        return;
    }

    // 遍历第二个链表，合并到第一个链表
    Prescription* current2 = head2;
    while (current2 != nullptr) {
        Prescription* temp2 = current2;
        current2 = current2->next;
        temp2->next = nullptr;

        // 检查第一个链表中是否已存在同名方剂
        bool found = false;
        Prescription* current1 = head1;
        while (current1 != nullptr) {
            if (current1->name == temp2->name) {
                // 合并权重
                current1->weight += temp2->weight;
                delete temp2;
                found = true;
                break;
            }
            current1 = current1->next;
        }

        // 如果不存在，添加到链表末尾
        if (!found) {
            current1 = head1;
            while (current1->next != nullptr) {
                current1 = current1->next;
            }
            current1->next = temp2;
        }
    }

    // 排序合并后的链表
    sortPrescriptions(head1);
}

// 插入证候和方剂
void AVLTree::insert(string syndrome, vector<Prescription> prescriptions) {
    if (prescriptions.empty()) {
        return; // 空方剂列表，无需插入
    }

    // 验证证候名称
    size_t syndromeStart = syndrome.find_first_not_of(" ");
    size_t syndromeEnd = syndrome.find_last_not_of(" ");
    if (syndromeStart == string::npos || syndromeEnd == string::npos) {
        return; // 空证候名称，无需插入
    }
    syndrome = syndrome.substr(syndromeStart, syndromeEnd - syndromeStart + 1);

    // 查找或插入证候节点
    AVLNode* node = searchNode(root, syndrome);

    if (node == nullptr) {
        // 证候不存在，插入新节点
        root = insertNode(root, syndrome);
        node = searchNode(root, syndrome);

        // 使用辅助函数构建方剂链表，O(n)时间复杂度
        node->head = vectorToPrescriptionList(prescriptions);

        // 排序新构建的链表
        sortPrescriptions(node->head);
    }
    else {
        // 证候已存在，构建临时链表并合并
        Prescription* tempHead = vectorToPrescriptionList(prescriptions);
        mergePrescriptions(node->head, tempHead);
        // mergePrescriptions已经包含排序，无需再次排序
    }
}

// 查找证候
AVLNode* AVLTree::search(string syndrome) {
    return searchNode(root, syndrome);
}

// 前缀匹配
vector<AVLNode*> AVLTree::prefixMatch(string prefix) {
    vector<AVLNode*> results;
    prefixMatchHelper(root, prefix, results);
    return results;
}

// 获取所有方剂（按权重降序）
vector<Prescription> AVLTree::getAllPrescriptions(AVLNode* node) {
    vector<Prescription> result;
    if (node == nullptr) {
        return result;
    }

    listToVector(node->head, result);
    return result;
}

// 获取Top-k方剂
vector<Prescription> AVLTree::getTopK(AVLNode* node, int k) {
    vector<Prescription> all = getAllPrescriptions(node);
    if (all.size() <= static_cast<vector<Prescription>::size_type>(k)) {
        return all;
    }
    return vector<Prescription>(all.begin(), all.begin() + k);
}

// 将方剂链表转换为向量
vector<Prescription> AVLTree::prescriptionListToVector(Prescription* head) {
    vector<Prescription> vec;
    listToVector(head, vec);
    return vec;
}

// 批量插入证候和方剂
void AVLTree::batchInsert(const vector<pair<string, vector<Prescription>>>& data) {
    for (const auto& item : data) {
        insert(item.first, item.second);
    }
}

// 从文件导入证候和方剂
bool AVLTree::importFromFile(const string& filename) {
    ifstream infile(filename);
    if (!infile.is_open()) {
        return false;
    }

    string line;
    string currentSyndrome;
    vector<Prescription> currentPrescriptions;

    while (getline(infile, line)) {
        // 跳过空行
        if (line.empty()) {
            // 处理当前证候和方剂
            if (!currentSyndrome.empty() && !currentPrescriptions.empty()) {
                insert(currentSyndrome, currentPrescriptions);
                currentSyndrome.clear();
                currentPrescriptions.clear();
            }
            continue;
        }

        // 查找逗号位置
        size_t commaPos = line.find(',');
        if (commaPos == string::npos) {
            // 没有逗号，是证候名称
            if (!currentSyndrome.empty() && !currentPrescriptions.empty()) {
                insert(currentSyndrome, currentPrescriptions);
                currentPrescriptions.clear();
            }
            currentSyndrome = line;
        }
        else {
            // 有逗号，是方剂信息
            string name = line.substr(0, commaPos);
            string weightStr = line.substr(commaPos + 1);

            // 去除空格
            size_t nameStart = name.find_first_not_of(" ");
            size_t nameEnd = name.find_last_not_of(" ");
            size_t weightStart = weightStr.find_first_not_of(" ");
            size_t weightEnd = weightStr.find_last_not_of(" ");

            if (nameStart == string::npos || nameEnd == string::npos ||
                weightStart == string::npos || weightEnd == string::npos) {
                continue; // 无效数据，跳过
            }

            name = name.substr(nameStart, nameEnd - nameStart + 1);
            weightStr = weightStr.substr(weightStart, weightEnd - weightStart + 1);

            // 转换权重
            int weight;
            try {
                weight = stoi(weightStr);
            }
            catch (...) {
                continue; // 权重无效，跳过
            }

            if (weight > 0 && !currentSyndrome.empty()) {
                currentPrescriptions.emplace_back(name, weight);
            }
        }
    }

    // 处理最后一个证候
    if (!currentSyndrome.empty() && !currentPrescriptions.empty()) {
        insert(currentSyndrome, currentPrescriptions);
    }

    infile.close();
    return true;
}

// 导出证候和方剂到文件
bool AVLTree::exportToFile(const string& filename) {
    ofstream outfile(filename);
    if (!outfile.is_open()) {
        return false;
    }

    // 辅助函数：递归导出所有节点
    function<void(AVLNode*)> exportNode = [&](AVLNode* node) {
        if (node == nullptr) {
            return;
        }

        // 先导出左子树
        exportNode(node->left);

        // 导出当前证候
        outfile << node->syndrome << endl;

        // 导出方剂列表
        Prescription* current = node->head;
        while (current != nullptr) {
            outfile << current->name << "," << current->weight << endl;
            current = current->next;
        }

        // 空行分隔不同证候
        outfile << endl;

        // 导出右子树
        exportNode(node->right);
        };

    // 开始导出
    exportNode(root);

    outfile.close();
    return true;
}

// 显示所有证候和方剂
void AVLTree::showAll() {
    if (root == nullptr) {
        cout << "┌────────────────────────────────────────┐\n";
        cout << "│        系统中暂无证候和方剂数据        │\n";
        cout << "└────────────────────────────────────────┘\n";
        return;
    }

    // 辅助函数：递归显示所有节点
    function<void(AVLNode*)> showNode = [&](AVLNode* node) {
        if (node == nullptr) {
            return;
        }

        // 先显示左子树
        showNode(node->left);

        // 显示当前证候
        cout << "\n┌────────────────────────────────────────┐\n";
        cout << "│              证候信息                  │\n";
        cout << "├────────────────────────────────────────┤\n";
        cout << "│  证候名称：" << node->syndrome;
        // 计算空格数，使边框对齐
        int spaces = 32 - node->syndrome.length();
        for (int i = 0; i < spaces; ++i) {
            cout << " ";
        }
        cout << "│\n";
        cout << "└────────────────────────────────────────┘\n";

        // 显示方剂列表
        cout << "┌────────────────────────────────────────┐\n";
        cout << "│          方剂列表（按权重降序）        │\n";
        cout << "├────────────────────────────────────────┤\n";
        Prescription* current = node->head;
        int count = 1;
        while (current != nullptr) {
            cout << "│ " << count << ". " << current->name;
            // 计算空格数，使权重对齐
            int spaces = 28 - current->name.length() - to_string(count).length() - 2;
            for (int j = 0; j < spaces; ++j) {
                cout << " ";
            }
            cout << current->weight << " │\n";
            current = current->next;
            count++;
        }
        cout << "└────────────────────────────────────────┘\n";

        // 显示右子树
        showNode(node->right);
        };

    // 开始显示
    cout << "\n┌────────────────────────────────────────┐\n";
    cout << "│       当前系统中的所有证候和方剂       │\n";
    cout << "└────────────────────────────────────────┘\n";
    showNode(root);
    cout << endl;
}



// 清屏函数
void clearScreen() {
    system("pause");
    system("cls");
}

// 显示菜单
void showMenu() {
    clearScreen();
    cout << "┌────────────────────────────────────────┐\n";
    cout << "│           证候-方剂快速匹配器          │\n";
    cout << "├────────────────────────────────────────┤\n";
    cout << "│  1. 精确查找证候                       │\n";
    cout << "│  2. 模糊查询（前缀匹配）               │\n";
    cout << "│  3. 插入新证候和方剂                   │\n";
    cout << "│  4. Top-k推荐                          │\n";
    cout << "│  5. 从文件导入数据                     │\n";
    cout << "│  6. 导出数据到文件                     │\n";
    cout << "│  7. 查看所有证候和方剂                 │\n";
    cout << "│  8. 退出                               │\n";
    cout << "└────────────────────────────────────────┘\n";
    cout << "请选择操作（1-8）：";
}

// 显示方剂
void showPrescriptions(vector<Prescription> prescriptions) {
    if (prescriptions.empty()) {
        cout << "┌────────────────────────────────────────┐\n";
        cout << "│           暂无方剂推荐                  │\n";
        cout << "└────────────────────────────────────────┘\n";
        return;
    }

    cout << "┌────────────────────────────────────────┐\n";
    cout << "│          方剂列表（按权重降序）        │\n";
    cout << "├────────────────────────────────────────┤\n";
    for (size_t i = 0; i < prescriptions.size(); ++i) {
        cout << "│ " << (i + 1) << ". " << prescriptions[i].name;
        // 计算空格数，使权重对齐
        int spaces = 28 - prescriptions[i].name.length() - to_string(i + 1).length() - 2;
        for (int j = 0; j < spaces; ++j) {
            cout << " ";
        }
        cout << prescriptions[i].weight << " │\n";
    }
    cout << "└────────────────────────────────────────┘\n";
}

// 显示证候和对应方剂
void showSyndromePrescriptions(AVLNode* node) {
    if (node == nullptr) {
        cout << "┌────────────────────────────────────────┐\n";
        cout << "│              未找到该证候              │\n";
        cout << "└────────────────────────────────────────┘\n";
        return;
    }

    cout << "┌────────────────────────────────────────┐\n";
    cout << "│              证候查询结果              │\n";
    cout << "├────────────────────────────────────────┤\n";
    cout << "│  证候名称：" << node->syndrome;
    // 计算空格数，使边框对齐
    int spaces = 32 - node->syndrome.length();
    for (int i = 0; i < spaces; ++i) {
        cout << " ";
    }
    cout << "│\n";
    cout << "└────────────────────────────────────────┘\n";

    vector<Prescription> prescriptions = AVLTree::prescriptionListToVector(node->head);
    showPrescriptions(prescriptions);
}

// 添加示例数据
void addSampleData(AVLTree& tree) {
    // 示例数据
    vector<pair<string, vector<pair<string, int>>>> sampleData = {
        {"风热犯肺", {{"桑菊汤", 90}, {"银翘散", 70}, {"清解散", 40}}},
        {"风寒束表", {{"麻黄汤", 95}, {"桂枝汤", 80}, {"荆防败毒散", 60}}},
        {"气虚感冒", {{"参苏饮", 85}, {"玉屏风散", 60}}},
        {"肺气虚弱", {{"补肺汤", 80}, {"黄芪建中汤", 55}}},
        {"气滞血瘀", {{"血府逐瘀汤", 90}, {"丹参饮", 70}}},
        {"肝火上炎", {{"龙胆泻肝汤", 95}, {"栀子清肝饮", 60}}},
        {"痰湿阻肺", {{"二陈汤", 80}, {"清金化痰汤", 55}}},
        {"痰热郁肺", {{"清气化痰丸", 90}, {"麻杏石甘汤", 65}}},
        {"阴虚火旺", {{"知柏地黄丸", 85}, {"大补阴丸", 70}}},
        {"肾阳虚衰", {{"金匮肾气丸", 95}, {"左归丸", 60}}},
        {"肝郁气滞", {{"柴胡疏肝散", 90}, {"逍遥散", 80}}},
        {"脾气虚弱", {{"四君子汤", 95}, {"参苓白术散", 85}}},
        {"脾胃湿热", {{"泻心汤", 80}, {"三仁汤", 65}}},
        {"湿热下注", {{"八正散", 90}, {"枸杞地黄丸", 55}}},
        {"寒湿困脾", {{"理中汤", 85}, {"平胃散", 70}}},
        {"阳明热盛", {{"白虎汤", 95}, {"调胃承气汤", 80}}},
        {"血热妄行", {{"清营汤", 90}, {"犀角地黄汤", 70}}},
        {"气血两虚", {{"归脾汤", 95}, {"八珍汤", 85}}},
        {"胃气上逆", {{"旋覆代赭汤", 85}, {"半夏厚朴汤", 70}}},
        {"肝肾不足", {{"六味地黄丸", 95}, {"杞菊地黄丸", 75}}},
        {"痰浊阻窍", {{"温胆汤", 90}, {"涤痰汤", 70}}},
        {"心火亢盛", {{"黄连解毒汤", 95}, {"导赤散", 75}}},
        {"心脾两虚", {{"归脾汤", 95}, {"甘麦大枣汤", 70}}},
        {"肺阴不足", {{"沙参麦冬汤", 85}, {"百合固金汤", 80}}},
        {"肝阳上亢", {{"天麻钩藤饮", 95}, {"镇肝熄风汤", 70}}},
        {"湿阻胆腑", {{"茵陈蒿汤", 90}, {"小柴胡汤", 75}}},
        {"肾阴亏虚", {{"六味地黄丸", 95}, {"左归饮", 70}}},
        {"瘀血内阻", {{"血府逐瘀汤", 95}, {"通窍活血汤", 80}}},
        {"脾胃虚寒", {{"理中丸", 90}, {"附子理中汤", 75}}},
        {"胃阴不足", {{"益胃汤", 85}, {"沙参麦冬汤", 75}}}
    };

    // 将示例数据插入AVL树
    for (const auto& data : sampleData) {
        vector<Prescription> prescriptions;
        for (const auto& p : data.second) {
            prescriptions.emplace_back(p.first, p.second);
        }
        tree.insert(data.first, prescriptions);
    }

    cout << "已加载示例数据（共" << sampleData.size() << "个证候）\n";
}

int main() {
    AVLTree tree;
    addSampleData(tree);

    int choice;
    while (true) {
        showMenu();
        cin >> choice;

        if (choice == 8) {
            cout << "感谢使用，再见！\n";
            break;
        }

        switch (choice) {
        case 1: {
            // 精确查找证候
            cout << "请输入要查找的证候：";
            string syndrome;
            cin >> syndrome;

            AVLNode* node = tree.search(syndrome);
            showSyndromePrescriptions(node);
            break;
        }
        case 2: {
            // 模糊查询（前缀匹配）
            cout << "请输入要匹配的前缀：";
            string prefix;
            cin >> prefix;

            vector<AVLNode*> results = tree.prefixMatch(prefix);
            if (results.empty()) {
                cout << "未找到匹配的证候\n";
            }
            else {
                cout << "找到" << results.size() << "个匹配的证候：\n";
                for (size_t i = 0; i < results.size(); ++i) {
                    cout << "\n" << i + 1 << ". ";
                    showSyndromePrescriptions(results[i]);
                }
            }
            break;
        }
        case 3: {
            // 插入新证候和方剂
            cout << "请输入证候名称（支持包含空格）：";
            string syndrome;

            // 清空可能存在的输入缓冲区
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            // 使用getline读取包含空格的证候名称
            getline(cin, syndrome);

            // 验证证候名称
            size_t syndromeStart = syndrome.find_first_not_of(" ");
            size_t syndromeEnd = syndrome.find_last_not_of(" ");
            if (syndromeStart == string::npos || syndromeEnd == string::npos) {
                cout << "证候名称不能为空\n";
                break;
            }
            syndrome = syndrome.substr(syndromeStart, syndromeEnd - syndromeStart + 1);

            vector<Prescription> prescriptions;
            cout << "请输入方剂信息（格式：名称,权重，输入0结束）：\n";
            cout << "例如：麻黄汤,95\n";
            while (true) {
                string input;
                getline(cin, input);

                // 跳过空行
                if (input.empty()) {
                    continue;
                }

                // 检查是否退出
                if (input == "0") {
                    break;
                }

                // 查找逗号位置
                size_t commaPos = input.find(',');
                if (commaPos == string::npos) {
                    cout << "输入格式错误，请使用：名称,权重\n";
                    continue;
                }

                // 提取方剂名称和权重
                string name = input.substr(0, commaPos);
                string weightStr = input.substr(commaPos + 1);

                // 去除名称前后空格
                size_t nameStart = name.find_first_not_of(" ");
                size_t nameEnd = name.find_last_not_of(" ");
                if (nameStart == string::npos || nameEnd == string::npos) {
                    cout << "方剂名称不能为空\n";
                    continue;
                }
                name = name.substr(nameStart, nameEnd - nameStart + 1);

                // 去除权重前后空格
                size_t weightStart = weightStr.find_first_not_of(" ");
                size_t weightEnd = weightStr.find_last_not_of(" ");
                if (weightStart == string::npos || weightEnd == string::npos) {
                    cout << "权重不能为空\n";
                    continue;
                }
                weightStr = weightStr.substr(weightStart, weightEnd - weightStart + 1);

                // 转换权重为整数
                int weight;
                try {
                    weight = stoi(weightStr);
                }
                catch (const invalid_argument&) {
                    cout << "权重必须是整数\n";
                    continue;
                }
                catch (const out_of_range&) {
                    cout << "权重数值过大\n";
                    continue;
                }

                // 检查权重是否为正数
                if (weight <= 0) {
                    cout << "权重必须是正整数\n";
                    continue;
                }

                // 添加有效方剂
                prescriptions.emplace_back(name, weight);
                cout << "已添加方剂：" << name << " (权重: " << weight << ")\n";
            }

            if (prescriptions.empty()) {
                cout << "未输入方剂信息，插入失败\n";
                break;
            }

            // 显示确认信息
            cout << "\n--- 确认插入信息 ---\n";
            cout << "证候名称：" << syndrome << "\n";
            cout << "方剂列表：\n";
            for (size_t i = 0; i < prescriptions.size(); ++i) {
                cout << i + 1 << ". " << prescriptions[i].name << ", " << prescriptions[i].weight << "\n";
            }

            // 询问用户是否确认插入
            cout << "\n确认插入以上信息吗？(y/n)：";
            string confirm;
            getline(cin, confirm);

            if (confirm == "y" || confirm == "Y") {
                tree.insert(syndrome, prescriptions);
                cout << "证候和方剂已成功插入\n";
            }
            else {
                cout << "插入已取消\n";
            }
            break;
        }
        case 4: {
            // Top-k推荐
            cout << "请输入要查找的证候：";
            string syndrome;
            cin >> syndrome;

            AVLNode* node = tree.search(syndrome);
            if (node == nullptr) {
                cout << "未找到该证候\n";
                break;
            }

            int k;
            cout << "请输入要推荐的方剂数量k：";
            cin >> k;

            vector<Prescription> topK = tree.getTopK(node, k);
            cout << "\n证候：" << node->syndrome << "\n";
            cout << "Top-" << k << "方剂推荐：\n";
            showPrescriptions(topK);
            break;
        }
        case 5: {
            // 从文件导入数据
            cout << "请输入要导入的文件名：";
            string filename;
            cin >> filename;

            if (tree.importFromFile(filename)) {
                cout << "数据导入成功\n";
            }
            else {
                cout << "数据导入失败，请检查文件路径和格式\n";
            }
            break;
        }
        case 6: {
            // 导出数据到文件
            cout << "请输入要导出的文件名：";
            string filename;
            cin >> filename;

            if (tree.exportToFile(filename)) {
                cout << "数据导出成功\n";
            }
            else {
                cout << "数据导出失败，请检查文件路径\n";
            }
            break;
        }
        case 7: {
            // 查看所有证候和方剂
            tree.showAll();
            break;
        }
        default:
            cout << "无效的选择，请重新输入\n";
            break;
        }
    }

    return 0;
}
