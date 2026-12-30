#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <stdexcept>
#include <utility>

using namespace std;



class Node {
public:

    int row;           // 元素所在的列
    int col;           // 元素所在的欄
    long long value;   // 元素的數值

    Node* rowLink;     // 列串列的下一個節點
    Node* colLink;     // 欄串列的下一個節點

    Node() {

        this->row = 0;
        this->col = 0;
        this->value = 0;

        this->rowLink = nullptr;
        this->colLink = nullptr;
    }
};



class Matrix {

private:

 

    struct Pool {

        Node* freeHead = nullptr;

        // 取得可使用的節點
        Node* acquire() {

            // 沒有可回收節點時，建立新節點
            if (freeHead == nullptr) {
                return new Node();
            }

            // 取得第一個可用節點
            Node* p = freeHead;

            // 可用串列移到下一個節點
            freeHead = p->rowLink;

            // 清除節點原本的資料
            *p = Node();

            return p;
        }

        // 回收節點
        void release(Node* p) {

            // 將原本的可用串列接在 p 後面
            p->rowLink = freeHead;

            // 清除原本的欄指標
            p->colLink = nullptr;

            // p 成為可用串列的新起點
            freeHead = p;
        }

        // 程式結束時釋放可用串列中的節點
        ~Pool() {

            while (freeHead != nullptr) {

                Node* p = freeHead;

                freeHead = p->rowLink;

                delete p;
            }
        }
    };

    // 所有 Matrix 物件共用同一個 Pool
    static Pool& pool() {

        static Pool p;

        return p;
    }

    // ===============================================
    // Matrix 資料成員
    // ===============================================

    Node* head;        // 共同標頭節點
    Node* dimensions;  // 儲存矩陣尺寸的節點
    Node* rowTail;     // 列串列的最後一個節點

    int terms;         // 非零元素數量

    // 取得矩陣列數
    int rows() const {

        return dimensions->row;
    }

    // 取得矩陣欄數
    int cols() const {

        return dimensions->col;
    }

    // ===============================================
    // append：加入非零元素
    // ===============================================

    void append(int r, int c, long long v) {

        // 稀疏矩陣不儲存數值為 0 的元素
        if (v == 0) {
            return;
        }

        // 取得可以使用的節點
        Node* p = pool().acquire();

        // 設定節點資料
        p->row = r;
        p->col = c;
        p->value = v;

        // 新節點指向共同標頭
        p->rowLink = head;

        // 原本的尾端指向新節點
        rowTail->rowLink = p;

        // 更新尾端指標
        rowTail = p;

        // 增加非零元素數量
        terms++;
    }

    // ===============================================
    // rebuildColumns：建立欄環狀鏈結串列
    // ===============================================

    void rebuildColumns() {

        // 記錄每一欄的第一個節點
        vector<Node*> first(cols(), nullptr);

        // 記錄每一欄的最後一個節點
        vector<Node*> last(cols(), nullptr);

        // 走訪列串列中的所有節點
        for (Node* p = head->rowLink;
            p != head;
            p = p->rowLink) {

            // 取得目前節點的欄索引
            int c = p->col;

            // 清除原本的欄指標
            p->colLink = nullptr;

            // 如果該欄目前沒有節點
            if (first[c] == nullptr) {

                first[c] = p;
            }
            else {

                // 將目前節點加入該欄的尾端
                last[c]->colLink = p;
            }

            // 更新該欄的最後一個節點
            last[c] = p;
        }

        // 從共同標頭開始連接
        Node* tail = head;

        // 按照欄索引由小到大走訪
        for (int c = 0; c < cols(); c++) {

            // 空欄直接跳過
            if (first[c] == nullptr) {
                continue;
            }

            // 將前一欄接到目前這一欄
            tail->colLink = first[c];

            // 更新尾端
            tail = last[c];
        }

        // 最後一個節點指回 head
        tail->colLink = head;
    }

    // ===============================================
    // swapState：交換兩個矩陣的內部資料
    // ===============================================

    void swapState(Matrix& other) {

        swap(head, other.head);

        swap(dimensions, other.dimensions);

        swap(rowTail, other.rowTail);

        swap(terms, other.terms);
    }

    // ===============================================
    // before：比較兩個節點的位置
    // ===============================================

    static bool before(Node* a, Node* b) {

        // 先比較 row
        if (a->row < b->row) {
            return true;
        }

        // 如果 row 相同，再比較 col
        if (a->row == b->row &&
            a->col < b->col) {

            return true;
        }

        return false;
    }

    // ===============================================
    // combine：加法及減法共用函式
    // sign = 1  代表加法
    // sign = -1 代表減法
    // ===============================================

    Matrix combine(const Matrix& b, int sign) const {

        // 加減法要求矩陣尺寸相同
        if (rows() != b.rows() ||
            cols() != b.cols()) {

            throw invalid_argument(
                "Matrix dimensions do not match!");
        }

        // 建立結果矩陣
        Matrix result(rows(), cols());

        // 指向 A 的第一個節點
        Node* p = head->rowLink;

        // 指向 B 的第一個節點
        Node* q = b.head->rowLink;

        // 只要其中一條串列還沒走完
        while (p != head || q != b.head) {

            // 情況一：
            // B 已結束，或 A 的節點位置較前面
            if (q == b.head ||
                (p != head && before(p, q))) {

                result.append(
                    p->row,
                    p->col,
                    p->value
                );

                p = p->rowLink;
            }

            // 情況二：
            // A 已結束，或 B 的節點位置較前面
            else if (p == head || before(q, p)) {

                result.append(
                    q->row,
                    q->col,
                    sign * q->value
                );

                q = q->rowLink;
            }

            // 情況三：
            // A 和 B 的節點位置相同
            else {

                result.append(
                    p->row,
                    p->col,
                    p->value + sign * q->value
                );

                p = p->rowLink;

                q = q->rowLink;
            }
        }

        // 建立結果矩陣的欄串列
        result.rebuildColumns();

        return result;
    }

public:

    // ===============================================
    // Constructor：建構子
    // ===============================================

    Matrix(int r = 0, int c = 0) {

        // 檢查矩陣尺寸
        if (r < 0 || c < 0) {

            throw invalid_argument(
                "Invalid dimensions!");
        }

        // 建立共同標頭
        head = pool().acquire();

        // 建立矩陣尺寸節點
        dimensions = pool().acquire();

        // 儲存矩陣的列數及欄數
        dimensions->row = r;
        dimensions->col = c;

        // 尺寸節點連接到共同標頭
        dimensions->rowLink = head;

        // 建立空的列環狀串列
        head->rowLink = head;

        // 建立空的欄環狀串列
        head->colLink = head;

        // 設定初始尾端
        rowTail = head;

        // 初始非零元素數量
        terms = 0;
    }

    // ===============================================
    // (c) Copy Constructor：複製建構子
    // ===============================================

    Matrix(const Matrix& a)
        : Matrix(a.rows(), a.cols()) {

        // 來源矩陣的第一個節點
        Node* p = a.head->rowLink;

        // 走訪來源矩陣
        while (p != a.head) {

            // 建立新節點並複製資料
            append(
                p->row,
                p->col,
                p->value
            );

            // 移動到下一個節點
            p = p->rowLink;
        }

        // 建立欄串列
        rebuildColumns();
    }

    // ===============================================
    // (d) Assignment Operator：指派運算子
    // ===============================================

    const Matrix& operator=(const Matrix& a) {

        // 避免自己指派給自己
        if (this != &a) {

            // 建立暫時矩陣並複製 a
            Matrix temp(a);

            // 交換目前矩陣及暫時矩陣的資料
            swapState(temp);
        }

        // 回傳目前物件
        return *this;
    }

    // ===============================================
    // (e) Destructor：解構子
    // ===============================================

    ~Matrix() {

        // 取得第一個非零節點
        Node* p = head->rowLink;

        // 走訪整個列串列
        while (p != head) {

            // 先記住下一個節點
            Node* next = p->rowLink;

            // 回收目前節點
            pool().release(p);

            // 移動到下一個節點
            p = next;
        }

        // 回收共同標頭
        pool().release(head);

        // 回收尺寸節點
        pool().release(dimensions);
    }

    // ===============================================
    // (a) operator>>：矩陣輸入
    // ===============================================

    friend istream& operator>>(istream& is, Matrix& m) {

        string line;

        int r, c;

        // 取得第一行矩陣尺寸
        if (!getline(is >> ws, line)) {
            return is;
        }

        // 將字串轉換成輸入串流
        stringstream dims(line);

        // 取得矩陣列數及欄數
        if (!(dims >> r >> c) ||
            r < 0 || c < 0) {

            // 設定輸入失敗狀態
            is.setstate(ios::failbit);

            return is;
        }

        // 建立暫時矩陣
        Matrix temp(r, c);

        // 記錄上一個元素的位置
        int prevR = -1;
        int prevC = -1;

        // 每次讀取一整行
        while (getline(is, line)) {

            // 跳過空白行
            if (line.find_first_not_of(" \t\r")
                == string::npos) {

                continue;
            }

            int i, j;

            long long v;

            stringstream ss(line);

            // 讀取 row、col、value
            if (!(ss >> i >> j >> v)) {

                is.setstate(ios::failbit);

                return is;
            }

            // 結束輸入的標記
            if (i == -1 && j == -1 && v == 0) {

                break;
            }

            // 檢查位置是否合法及是否按照順序輸入
            if (i < 0 || i >= r ||
                j < 0 || j >= c ||
                i < prevR ||
                (i == prevR && j <= prevC)) {

                is.setstate(ios::failbit);

                return is;
            }

            // 加入非零元素
            temp.append(i, j, v);

            // 更新上一個元素的位置
            prevR = i;
            prevC = j;
        }

        // 檢查是否發生嚴重輸入錯誤
        if (is.bad()) {
            return is;
        }

        // 支援正常讀取至檔案結尾
        if (is.eof()) {

            is.clear(
                is.rdstate() & ~ios::failbit
            );
        }

        // 建立欄串列
        temp.rebuildColumns();

        // 將暫時矩陣的資料交給 m
        m.swapState(temp);

        return is;
    }

    // ===============================================
    // (b) operator<<：矩陣輸出
    // ===============================================

    friend ostream& operator<<(ostream& os,
        const Matrix& m) {

        // 輸出矩陣大小
        os << "Dimensions: "
            << m.rows() << " x "
            << m.cols() << endl;

        // 輸出非零元素數量
        os << "Nonzero terms: "
            << m.terms << endl;

        os << "Row Col Value" << endl;

        // 從第一個節點開始走訪
        Node* p = m.head->rowLink;

        while (p != m.head) {

            // 輸出三元組
            os << p->row << " "
                << p->col << " "
                << p->value << endl;

            // 移動到下一個節點
            p = p->rowLink;
        }

        return os;
    }

    // ===============================================
    // (f) operator+：矩陣加法
    // ===============================================

    Matrix operator+(const Matrix& b) const {

        return combine(b, 1);
    }

    // ===============================================
    // (g) operator-：矩陣減法
    // ===============================================

    Matrix operator-(const Matrix& b) const {

        return combine(b, -1);
    }

    // ===============================================
    // (h) operator*：矩陣乘法
    // ===============================================

    Matrix operator*(const Matrix& b) const {

        // A 的欄數必須等於 B 的列數
        if (cols() != b.rows()) {

            throw invalid_argument(
                "Cannot multiply these matrices!");
        }

        // 結果矩陣的尺寸
        Matrix result(rows(), b.cols());

        // A 第一個非空列的起點
        Node* aStart = head->rowLink;

        // 逐列走訪 A
        while (aStart != head) {

            // 記錄目前 A 的列索引
            int i = aStart->row;

            // 尋找該列的結束位置
            Node* aEnd = aStart;

            while (aEnd != head &&
                aEnd->row == i) {

                aEnd = aEnd->rowLink;
            }

            // B 第一個非空欄的起點
            Node* bStart = b.head->colLink;

            // 逐欄走訪 B
            while (bStart != b.head) {

                // 記錄目前 B 的欄索引
                int j = bStart->col;

                // 尋找該欄的結束位置
                Node* bEnd = bStart;

                while (bEnd != b.head &&
                    bEnd->col == j) {

                    bEnd = bEnd->colLink;
                }

                // p 負責走訪 A 的目前列
                Node* p = aStart;

                // q 負責走訪 B 的目前欄
                Node* q = bStart;

                // 儲存內積結果
                long long sum = 0;

                // 逐一比較兩個串列
                while (p != aEnd && q != bEnd) {

                    // A 的欄索引較小
                    if (p->col < q->row) {

                        p = p->rowLink;
                    }

                    // B 的列索引較小
                    else if (p->col > q->row) {

                        q = q->colLink;
                    }

                    // A 的欄索引與 B 的列索引相同
                    else {

                        // 將兩個數值相乘後累加
                        sum += p->value * q->value;

                        // 兩個指標移動到下一個節點
                        p = p->rowLink;

                        q = q->colLink;
                    }
                }

                // 加入內積結果，為 0 則自動忽略
                result.append(i, j, sum);

                // 移動到 B 的下一個非空欄
                bStart = bEnd;
            }

            // 移動到 A 的下一個非空列
            aStart = aEnd;
        }

        // 建立結果矩陣的欄串列
        result.rebuildColumns();

        return result;
    }

    // ===============================================
    // (i) Transpose：矩陣轉置
    // ===============================================

    Matrix Transpose() const {

        // 交換列數及欄數
        Matrix result(cols(), rows());

        // 從原本的欄串列開始走訪
        Node* p = head->colLink;

        while (p != head) {

            // 交換 row 和 col
            result.append(
                p->col,
                p->row,
                p->value
            );

            // 移動至下一個節點
            p = p->colLink;
        }

        // 建立轉置後的欄串列
        result.rebuildColumns();

        return result;
    }
};

// ===================================================
// main：主程式
// ===================================================

int main() {

    // 建立兩個空矩陣
    Matrix A;
    Matrix B;

    int choice;

    while (true) {

        cout << "\n===== Sparse Matrix System =====" << endl;
        cout << "1. Input Matrix A" << endl;
        cout << "2. Input Matrix B" << endl;
        cout << "3. Output A and B" << endl;
        cout << "4. Addition (A+B)" << endl;
        cout << "5. Subtraction (A-B)" << endl;
        cout << "6. Multiplication (A*B)" << endl;
        cout << "7. Transpose A" << endl;
        cout << "8. Transpose B" << endl;
        cout << "9. Test Copy Constructor" << endl;
        cout << "10. Test Assignment Operator" << endl;
        cout << "0. Exit" << endl;
        cout << "Choice: ";

        // 讀取使用者選擇
        if (!(cin >> choice)) {
            break;
        }

        try {

            switch (choice) {

            // =======================================
            // 輸入矩陣
            // =======================================

            case 1:
            case 2: {

                // 選擇要輸入 A 還是 B
                Matrix& target = (choice == 1) ? A : B;

                cout << "Input Matrix "
                    << (choice == 1 ? "A" : "B")
                    << ":" << endl;

                cout << "First line: rows cols" << endl;
                cout << "Next lines: row col value" << endl;
                cout << "End with -1 -1 0" << endl;

                // 呼叫 operator>>
                if (cin >> target) {

                    cout << "Matrix created!" << endl;
                }
                else {

                    cout << "Invalid input!" << endl;

                    if (cin.eof() || cin.bad()) {
                        return 0;
                    }

                    // 清除輸入失敗狀態
                    cin.clear();
                }

                break;
            }

            // =======================================
            // 輸出矩陣 A 及 B
            // =======================================

            case 3: {

                cout << "\nMatrix A:" << endl;

                cout << A;

                cout << "\nMatrix B:" << endl;

                cout << B;

                break;
            }

            // =======================================
            // 矩陣加法
            // =======================================

            case 4: {

                Matrix C = A + B;

                cout << "A + B:" << endl;

                cout << C;

                break;
            }

            // =======================================
            // 矩陣減法
            // =======================================

            case 5: {

                Matrix C = A - B;

                cout << "A - B:" << endl;

                cout << C;

                break;
            }

            // =======================================
            // 矩陣乘法
            // =======================================

            case 6: {

                Matrix C = A * B;

                cout << "A * B:" << endl;

                cout << C;

                break;
            }

            // =======================================
            // 矩陣 A 轉置
            // =======================================

            case 7: {

                Matrix C = A.Transpose();

                cout << "Transpose of A:" << endl;

                cout << C;

                break;
            }

            // =======================================
            // 矩陣 B 轉置
            // =======================================

            case 8: {

                Matrix C = B.Transpose();

                cout << "Transpose of B:" << endl;

                cout << C;

                break;
            }

            // =======================================
            // 測試複製建構子
            // =======================================

            case 9: {

                Matrix C(A);

                cout << "Copy of A:" << endl;

                cout << C;

                break;
            }

            // =======================================
            // 測試指派運算子
            // =======================================

            case 10: {

                Matrix C;

                C = A;

                cout << "Assigned Matrix:" << endl;

                cout << C;

                break;
            }

            // =======================================
            // 結束程式
            // =======================================

            case 0:

                cout << "Program closed!" << endl;

                return 0;

            default:

                cout << "Invalid choice!" << endl;

                break;
            }
        }

        // 處理矩陣尺寸錯誤
        catch (const invalid_argument& e) {

            cerr << "Error: " << e.what() << endl;
        }
    }

    return 0;
}
