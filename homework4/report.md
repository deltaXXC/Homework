# 41143268

作業四

## 解題說明

這次作業使用C++來實作稀疏矩陣（Sparse Matrix）的運算，由於稀疏矩陣中有大量的元素為0，因此不需要使用二維陣列儲存所有元素，只需要儲存非零元素即可。透過有共同頭節點的兩個環狀鏈結串列來建立五個欄位row、col、value、rowLink及colLink，而row存元素所在的列，col存元素所在的欄，value存元素的數值，rowLink及colLink分別存放依照列及欄排列的下一個節點位置，來實現輸入、輸出、複製建構子、指定運算子、解構子、加法、減法、乘法及矩陣轉置等功能，同時使用 Available List 回收不再使用的節點。

### 解題策略

首先建立 Node 類別，用來儲存矩陣中非零元素的位置、數值及兩個鏈結指標。接著建立 Matrix 類別，透過head建立兩個環狀鏈結串列，另外建立dimensions節點儲存矩陣的列數及欄數，使用rowTail記錄列串列的最後一個節點。

輸入時先將非零元素按照row及col由小到大的順序排列，利用 append() 將節點加入列串列的尾端，再透過 rebuildColumns() 建立依照col排列的欄串列。

矩陣加法及減法透過兩個指標比較元素的位置，若位置相同則將數值相加或相減，若運算結果為0則不建立節點。矩陣乘法透過第一個矩陣的rowLink及第二個矩陣的colLink計算內積，矩陣轉置則透過colLink走訪所有節點並交換row及col。最後使用 Available List 回收不再使用的節點，使節點可以重複使用，減少重新配置記憶體的次數。

## 程式實作

以下為主要程式碼：

### 1. Node 節點

建立 Node 類別儲存矩陣中的非零元素，使用row及col儲存元素的位置，value儲存元素的數值，並透過rowLink及colLink指向兩個串列中的下一個節點。

```cpp
class Node {
public:
    int row;
    int col;
    long long value;

    Node* rowLink;
    Node* colLink;

    Node() {
        this->row = 0;
        this->col = 0;
        this->value = 0;

        this->rowLink = nullptr;
        this->colLink = nullptr;
    }
};
```

### 2. 建立環狀鏈結串列

建立一個共同的 Header Node，並讓head的rowLink及colLink都指向自己，代表目前兩個鏈結串列都沒有任何資料。另外建立dimensions節點儲存矩陣的尺寸，並讓rowTail指向head，將非零元素數量terms設為0。

```cpp
Matrix(int r = 0, int c = 0) {
    if (r < 0 || c < 0) {
        throw invalid_argument("Invalid dimensions!");
    }

    head = pool().acquire();
    dimensions = pool().acquire();

    dimensions->row = r;
    dimensions->col = c;
    dimensions->rowLink = head;

    head->rowLink = head;
    head->colLink = head;

    rowTail = head;
    terms = 0;
}
```

假設有一個稀疏矩陣：

$$
A=
\begin{bmatrix}
0&5&0\\
3&0&0\\
0&2&7
\end{bmatrix}
$$

只需要建立4個非零元素的節點。

兩個環狀鏈結串列的排列方式如下：

```text
Row List:
HEAD -> (0,1,5) -> (1,0,3) -> (2,1,2) -> (2,2,7) -> HEAD

Column List:
HEAD -> (1,0,3) -> (0,1,5) -> (2,1,2) -> (2,2,7) -> HEAD
```

兩個串列使用的是同一批節點，只是連接的順序不同。

### 3. 新增節點

新增節點時，先判斷元素的數值是否為0，如果是0則不需要建立節點。

接著透過 acquire() 從 Available List 取得可以使用的節點，因為已經使用rowTail記錄最後一個節點的位置，因此不需要像之前的作業一樣，從head開始尋找最後一個節點，可以直接將新的節點加入串列的尾端。

```cpp
void append(int r, int c, long long v) {
    if (v == 0) {
        return;
    }

    Node* p = pool().acquire();

    p->row = r;
    p->col = c;
    p->value = v;

    p->rowLink = head;

    rowTail->rowLink = p;

    rowTail = p;

    terms++;
}
```

### 4. 建立欄鏈結串列

由於 append() 只會建立依照row排列的鏈結串列，因此需要透過 rebuildColumns() 建立第二個鏈結串列。

使用兩個vector，分別記錄每一欄的第一個節點及最後一個節點。透過走訪rowLink，將相同col的節點連接在一起，最後再依照col由小到大的順序將各欄連接，並讓最後一個節點指回head。

```cpp
void rebuildColumns() {
    vector<Node*> first(cols(), nullptr);
    vector<Node*> last(cols(), nullptr);

    for (Node* p = head->rowLink;
        p != head;
        p = p->rowLink) {

        int c = p->col;

        p->colLink = nullptr;

        if (first[c] == nullptr) {
            first[c] = p;
        }
        else {
            last[c]->colLink = p;
        }

        last[c] = p;
    }

    Node* tail = head;

    for (int c = 0; c < cols(); c++) {

        if (first[c] == nullptr) {
            continue;
        }

        tail->colLink = first[c];

        tail = last[c];
    }

    tail->colLink = head;
}
```

這裡使用vector的目的是暫時記錄每一欄的節點位置，而不是使用陣列儲存矩陣中的所有資料。

### 5. 矩陣輸入

利用運算子多載，讓使用者可以透過 cin >> A 的方式輸入矩陣。

第一行輸入矩陣的列數及欄數，後面每一行輸入元素的row、col及value，最後輸入 -1 -1 0 代表結束輸入。

輸入時需要檢查元素的位置是否超出矩陣的範圍，並且確認元素是否按照row及col由小到大的順序排列。

先使用暫時矩陣temp儲存輸入資料，當輸入完成後再將資料交給原本的矩陣，避免輸入錯誤時破壞原本的資料。

```cpp
friend istream& operator>>(istream& is, Matrix& m) {
    string line;

    int r, c;

    if (!getline(is >> ws, line)) {
        return is;
    }

    stringstream dims(line);

    if (!(dims >> r >> c) ||
        r < 0 || c < 0) {

        is.setstate(ios::failbit);

        return is;
    }

    Matrix temp(r, c);

    int prevR = -1;
    int prevC = -1;

    while (getline(is, line)) {

        if (line.find_first_not_of(" \t\r")
            == string::npos) {

            continue;
        }

        int i, j;

        long long v;

        stringstream ss(line);

        if (!(ss >> i >> j >> v)) {

            is.setstate(ios::failbit);

            return is;
        }

        if (i == -1 && j == -1 && v == 0) {
            break;
        }

        if (i < 0 || i >= r ||
            j < 0 || j >= c ||
            i < prevR ||
            (i == prevR && j <= prevC)) {

            is.setstate(ios::failbit);

            return is;
        }

        temp.append(i, j, v);

        prevR = i;
        prevC = j;
    }

    if (is.bad()) {
        return is;
    }

    if (is.eof()) {
        is.clear(is.rdstate() & ~ios::failbit);
    }

    temp.rebuildColumns();

    m.swapState(temp);

    return is;
}
```

### 6. 矩陣輸出

利用 operator<< 輸出矩陣的尺寸、非零元素數量及每個非零元素的row、col及value。

因為rowLink已經按照row及col由小到大的順序排列，因此只需要從head開始走訪所有節點，不需要額外進行排序。

```cpp
friend ostream& operator<<(ostream& os,
    const Matrix& m) {

    os << "Dimensions: "
        << m.rows() << " x "
        << m.cols() << endl;

    os << "Nonzero terms: "
        << m.terms << endl;

    os << "Row Col Value" << endl;

    Node* p = m.head->rowLink;

    while (p != m.head) {

        os << p->row << " "
            << p->col << " "
            << p->value << endl;

        p = p->rowLink;
    }

    return os;
}
```

### 7. 複製建構子

先建立一個與來源矩陣相同尺寸的空矩陣，接著走訪來源矩陣中的所有節點，透過 append() 建立新的節點並複製資料，最後透過 rebuildColumns() 建立欄串列。

使用這種方式進行深層複製（Deep Copy），使兩個矩陣擁有各自的節點，避免修改或刪除其中一個矩陣時影響另外一個矩陣。

```cpp
Matrix(const Matrix& a)
    : Matrix(a.rows(), a.cols()) {

    Node* p = a.head->rowLink;

    while (p != a.head) {

        append(
            p->row,
            p->col,
            p->value
        );

        p = p->rowLink;
    }

    rebuildColumns();
}
```

### 8. 指定運算子

先判斷目前物件與來源物件是否相同，避免自己指定給自己。

接著使用複製建構子建立暫時矩陣temp，再透過 swapState() 交換目前矩陣及暫時矩陣的資料。

當函式結束後，temp會自動執行解構子，將原本矩陣的節點放回 Available List。

```cpp
const Matrix& operator=(const Matrix& a) {

    if (this != &a) {

        Matrix temp(a);

        swapState(temp);
    }

    return *this;
}
```

交換兩個矩陣的資料：

```cpp
void swapState(Matrix& other) {

    swap(head, other.head);

    swap(dimensions, other.dimensions);

    swap(rowTail, other.rowTail);

    swap(terms, other.terms);
}
```

### 9. 解構子

從列串列的第一個節點開始走訪，先記錄下一個節點的位置，接著透過 release() 將目前的節點回收到 Available List。

因為rowLink及colLink使用的是同一批節點，因此只需要走訪其中一條鏈結串列進行回收，避免相同的節點被回收兩次。

最後再回收共同的頭節點及儲存矩陣尺寸的節點。

```cpp
~Matrix() {

    Node* p = head->rowLink;

    while (p != head) {

        Node* next = p->rowLink;

        pool().release(p);

        p = next;
    }

    pool().release(head);

    pool().release(dimensions);
}
```

### 10. 矩陣加法

矩陣加法需要兩個矩陣的列數及欄數完全相同才能進行。

根據矩陣加法公式：

$$
C_{ij}=A_{ij}+B_{ij}
$$

首先建立 before() 比較兩個節點的位置，先比較row的大小，如果row相同則比較col的大小。

```cpp
static bool before(Node* a, Node* b) {

    if (a->row < b->row) {
        return true;
    }

    if (a->row == b->row &&
        a->col < b->col) {

        return true;
    }

    return false;
}
```

由於矩陣加法及減法的執行方式相同，因此使用 combine() 來實現兩個功能，利用sign決定矩陣B的數值是否需要改成相反數。

使用兩個指標p及q分別走訪矩陣A及矩陣B，如果A的位置較前面則將A的元素加入結果，如果B的位置較前面則將B的元素加入結果。如果兩個元素的位置相同，則將兩個元素的數值進行運算。

```cpp
Matrix combine(const Matrix& b, int sign) const {

    if (rows() != b.rows() ||
        cols() != b.cols()) {

        throw invalid_argument(
            "Matrix dimensions do not match!");
    }

    Matrix result(rows(), cols());

    Node* p = head->rowLink;

    Node* q = b.head->rowLink;

    while (p != head || q != b.head) {

        if (q == b.head ||
            (p != head && before(p, q))) {

            result.append(
                p->row,
                p->col,
                p->value
            );

            p = p->rowLink;
        }

        else if (p == head || before(q, p)) {

            result.append(
                q->row,
                q->col,
                sign * q->value
            );

            q = q->rowLink;
        }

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

    result.rebuildColumns();

    return result;
}
```

矩陣加法只需要將sign設為1，再呼叫 combine()。

```cpp
Matrix operator+(const Matrix& b) const {

    return combine(b, 1);
}
```

若兩個元素相加後的數值為0，則 append() 不會建立該節點。

### 11. 矩陣減法

矩陣減法與加法的方式相同，只需要將矩陣B中的數值改成相反數，再與矩陣A相加。

根據矩陣減法公式：

$$
C_{ij}=A_{ij}-B_{ij}
$$

因此只需要將sign設為-1，並使用相同的 combine() 函式。

```cpp
Matrix operator-(const Matrix& b) const {

    return combine(b, -1);
}
```

### 12. 矩陣乘法

矩陣乘法需要先確認矩陣A的欄數是否等於矩陣B的列數，如果矩陣A的大小為 $r\times s$，矩陣B的大小為 $s\times c$，則結果矩陣的大小為 $r\times c$。

根據矩陣乘法公式：

$$
C_{ij}=\sum_{k=0}^{s-1}A_{ik}B_{kj}
$$

使用aStart及aEnd記錄矩陣A目前這一列的起點及結束位置，再透過bStart及bEnd記錄矩陣B目前這一欄的起點及結束位置。

透過比較p->col及q->row判斷兩個元素是否需要相乘，如果兩個索引相同，則將元素的數值相乘並累加至sum，如果索引不同則將索引較小的指標移動至下一個節點。

當內積計算完成後，再透過 append() 將結果加入矩陣。

```cpp
Matrix operator*(const Matrix& b) const {

    if (cols() != b.rows()) {

        throw invalid_argument(
            "Cannot multiply these matrices!");
    }

    Matrix result(rows(), b.cols());

    Node* aStart = head->rowLink;

    while (aStart != head) {

        int i = aStart->row;

        Node* aEnd = aStart;

        while (aEnd != head &&
            aEnd->row == i) {

            aEnd = aEnd->rowLink;
        }

        Node* bStart = b.head->colLink;

        while (bStart != b.head) {

            int j = bStart->col;

            Node* bEnd = bStart;

            while (bEnd != b.head &&
                bEnd->col == j) {

                bEnd = bEnd->colLink;
            }

            Node* p = aStart;

            Node* q = bStart;

            long long sum = 0;

            while (p != aEnd && q != bEnd) {

                if (p->col < q->row) {

                    p = p->rowLink;
                }

                else if (p->col > q->row) {

                    q = q->colLink;
                }

                else {

                    sum += p->value * q->value;

                    p = p->rowLink;

                    q = q->colLink;
                }
            }

            result.append(i, j, sum);

            bStart = bEnd;
        }

        aStart = aEnd;
    }

    result.rebuildColumns();

    return result;
}
```

例如：

$$
\begin{bmatrix}
2&3\\
0&4
\end{bmatrix}
\begin{bmatrix}
-2&0\\
5&6
\end{bmatrix}
=
\begin{bmatrix}
11&18\\
20&24
\end{bmatrix}
$$

其中第0列第0欄的計算方式為：

$$
C_{00}=2\times(-2)+3\times5=11
$$

由於稀疏矩陣不儲存數值為0的元素，因此可以直接跳過與0相乘的運算。

### 13. 矩陣轉置

矩陣轉置的方式是將矩陣的row及col交換，並且交換原本矩陣的列數及欄數。

根據矩陣轉置公式：

$$
(A^T)_{ji}=A_{ij}
$$

由於原本的colLink是按照col及row的順序排列，當交換row及col後，剛好就是新矩陣需要的排列順序，因此可以直接透過 append() 將節點加入結果矩陣，不需要另外排序。

```cpp
Matrix Transpose() const {

    Matrix result(cols(), rows());

    Node* p = head->colLink;

    while (p != head) {

        result.append(
            p->col,
            p->row,
            p->value
        );

        p = p->colLink;
    }

    result.rebuildColumns();

    return result;
}
```

### 14. Available List

當需要新增節點時，先檢查 Available List 是否存在可以使用的節點。

如果沒有可使用的節點，才使用new配置記憶體，否則直接取出原本的節點並清除節點中的資料。

```cpp
Node* acquire() {

    if (freeHead == nullptr) {
        return new Node();
    }

    Node* p = freeHead;

    freeHead = p->rowLink;

    *p = Node();

    return p;
}
```

當回收節點時，不直接使用delete，而是將節點放回 Available List 的第一個節點，供下次新增節點時使用。

```cpp
void release(Node* p) {

    p->rowLink = freeHead;

    p->colLink = nullptr;

    freeHead = p;
}
```

當程式結束時，再透過 Pool 的解構子釋放 Available List 中所有剩餘的節點。

```cpp
~Pool() {

    while (freeHead != nullptr) {

        Node* p = freeHead;

        freeHead = p->rowLink;

        delete p;
    }
}
```

## 效能分析

假設矩陣A有 $n$ 個非零元素，矩陣B有 $m$ 個非零元素，矩陣A的尺寸為 $r\times c$。

進行矩陣乘法時，假設矩陣B的尺寸為 $c\times d$，矩陣A有 $p$ 個非空列，矩陣B有 $q$ 個非空欄。

### 1. 鏈結串列及基本功能時間複雜度

| 功能 | 時間複雜度 | 說明 |
|------|------------|------|
| Constructor | $O(1)$ | 只需要建立共同標頭及尺寸節點 |
| append | $O(1)$ | 透過rowTail直接新增節點至尾端 |
| rebuildColumns | $O(n+c)$ | 需要走訪所有非零元素及所有欄 |
| before | $O(1)$ | 只需要比較兩個節點的row及col |
| swapState | $O(1)$ | 交換固定數量的指標及變數 |
| acquire | $O(1)$ | 從 Available List 第一個節點取得節點 |
| release | $O(1)$ | 將節點放回 Available List 第一個節點 |
| operator>> | $O(k+c+n_{old}+1)$ | 讀取k組三元組、建立欄串列及回收舊節點 |
| operator<< | $O(n+1)$ | 走訪所有非零元素並輸出 |
| Copy Constructor | $O(n+c+1)$ | 逐一複製所有非零元素並建立欄串列 |
| Assignment Operator | $O(n+n_{old}+c+1)$ | 複製新資料及回收原本的資料 |
| Destructor | $O(n+1)$ | 逐一回收所有非零節點、頭節點及尺寸節點 |

其中 $n_{old}$ 為原本矩陣的非零元素數量。

### 2. 矩陣加法

時間複雜度：

$$
O(n+m+c+1)
$$

需要走訪矩陣A及矩陣B，共有 $n+m$ 個非零元素。

與作業三的多項式加法不同，這次使用兩個指標比較元素的位置，並透過rowTail直接將結果加入串列的尾端，不需要每次新增節點時重新尋找位置。

因此走訪兩個矩陣的時間複雜度為：

$$
O(n+m)
$$

最後還需要建立結果矩陣的欄串列，因此總時間複雜度為：

$$
O(n+m+c+1)
$$

空間複雜度：

$$
O(n+m+c+1)
$$

最壞情況下，兩個矩陣的非零元素位置都不同，因此結果最多具有 $n+m$ 個非零節點。

另外 rebuildColumns() 需要使用兩個大小為c的vector，因此還需要 $O(c)$ 的暫時空間。

### 3. 矩陣減法

時間複雜度：

$$
O(n+m+c+1)
$$

矩陣減法與加法的執行方式相同，只有第二個矩陣的數值需要改為相反數，因此時間複雜度相同。

空間複雜度：

$$
O(n+m+c+1)
$$

### 4. 矩陣乘法

時間複雜度：

$$
O(n+qn+pm+d+1)
$$

矩陣乘法需要將矩陣A的每一個非空列與矩陣B的每一個非空欄計算內積。

假設矩陣A有 $p$ 個非空列，矩陣B有 $q$ 個非空欄。

矩陣A的非零元素在與矩陣B的所有非空欄進行運算時，最壞情況下需要走訪q次，因此需要：

$$
O(qn)
$$

矩陣B的非零元素在與矩陣A的所有非空列進行運算時，最壞情況下需要走訪p次，因此需要：

$$
O(pm)
$$

另外還需要走訪矩陣A的各列邊界及建立結果矩陣的欄串列，因此總時間複雜度為：

$$
O(n+qn+pm+d+1)
$$

當兩個矩陣皆具有非零元素時，可以簡化為：

$$
O(qn+pm+d)
$$

空間複雜度：

$$
O(pq+d+1)
$$

最壞情況下，矩陣A的每一個非空列與矩陣B的每一個非空欄都會產生非零結果，因此結果最多具有 $pq$ 個非零元素。

另外建立結果矩陣的欄串列需要 $O(d)$ 的暫時空間。

### 5. 矩陣轉置

時間複雜度：

$$
O(n+r+1)
$$

需要走訪矩陣中的所有非零元素，並將每個元素的row及col交換。

因為轉置後的矩陣具有r個欄，因此建立欄串列需要 $O(n+r)$ 的時間。

空間複雜度：

$$
O(n+r+1)
$$

矩陣轉置不會改變非零元素的數量，因此結果仍然具有n個非零元素，建立欄串列另外需要 $O(r)$ 的暫時空間。

### 6. 稀疏矩陣與一般二維陣列的比較

| 功能 | 一般二維陣列 | 稀疏矩陣 |
|------|-------------|----------|
| 儲存空間 | $O(rc)$ | $O(n+1)$ |
| 矩陣加法 | $O(rc)$ | $O(n+m+c+1)$ |
| 矩陣減法 | $O(rc)$ | $O(n+m+c+1)$ |
| 矩陣乘法 | $O(rcd)$ | $O(n+qn+pm+d+1)$ |
| 矩陣轉置 | $O(rc)$ | $O(n+r+1)$ |

一般二維陣列需要儲存矩陣中的所有元素，而稀疏矩陣只需要儲存非零元素。

如果矩陣中有大量數值為0的元素，則可以減少需要儲存及走訪的元素數量。

但是每個鏈結串列的節點還需要儲存row、col及兩個指標，因此當矩陣中的非零元素過多時，不一定會比一般二維陣列節省空間。

以上空間複雜度不包含其他已存在的矩陣及 Available List 中尚未重新使用的節點。

## 測試與驗證

### 測試案例

假設矩陣A為：

$$
A=
\begin{bmatrix}
2&3\\
0&4
\end{bmatrix}
$$

矩陣B為：

$$
B=
\begin{bmatrix}
-2&0\\
5&6
\end{bmatrix}
$$

| 測試案例 | 測試功能 | 輸入 | 預期輸出 | 實際輸出 |
|----------|----------|------|----------|----------|
| 測試一 | 矩陣輸入及輸出 | A、B | 2×2，各有3個非零元素 | 2×2，各有3個非零元素 |
| 測試二 | 矩陣加法 | A+B | (0,1,3)、(1,0,5)、(1,1,10) | (0,1,3)、(1,0,5)、(1,1,10) |
| 測試三 | 矩陣減法 | A-B | (0,0,4)、(0,1,3)、(1,0,-5)、(1,1,-2) | (0,0,4)、(0,1,3)、(1,0,-5)、(1,1,-2) |
| 測試四 | 矩陣乘法 | A*B | (0,0,11)、(0,1,18)、(1,0,20)、(1,1,24) | (0,0,11)、(0,1,18)、(1,0,20)、(1,1,24) |
| 測試五 | 矩陣轉置 | A.Transpose() | (0,0,2)、(1,0,3)、(1,1,4) | (0,0,2)、(1,0,3)、(1,1,4) |
| 測試六 | 矩陣轉置 | B.Transpose() | (0,0,-2)、(0,1,5)、(1,1,6) | (0,0,-2)、(0,1,5)、(1,1,6) |
| 測試七 | 複製建構子 | Matrix C(A) | C與A的內容相同 | C與A的內容相同 |
| 測試八 | 指定運算子 | C=A | C與A的內容相同 | C與A的內容相同 |

在矩陣加法中，第0列第0欄的數值為：

$$
2+(-2)=0
$$

因此結果矩陣中不會建立該位置的節點，可以驗證 append() 是否正確忽略數值為0的元素。

### 編譯與執行指令

```shell
g++ -std=c++11 -Wall -Wextra -pedantic main.cpp -o homework4.exe
.\homework4.exe
```

程式使用C++11模式編譯，並測試功能選單1至10及正常離開功能。

### 測試輸入

```text
1
2 2
0 0 2
0 1 3
1 1 4
-1 -1 0

2
2 2
0 0 -2
1 0 5
1 1 6
-1 -1 0

3
4
5
6
7
8
9
10
0
```

### 預期執行結果

以下省略重複出現的功能選單，只保留主要運算結果。

```text
Matrix created!
Matrix created!

Matrix A:
Dimensions: 2 x 2
Nonzero terms: 3
Row Col Value
0 0 2
0 1 3
1 1 4

Matrix B:
Dimensions: 2 x 2
Nonzero terms: 3
Row Col Value
0 0 -2
1 0 5
1 1 6

A + B:
Dimensions: 2 x 2
Nonzero terms: 3
Row Col Value
0 1 3
1 0 5
1 1 10

A - B:
Dimensions: 2 x 2
Nonzero terms: 4
Row Col Value
0 0 4
0 1 3
1 0 -5
1 1 -2

A * B:
Dimensions: 2 x 2
Nonzero terms: 4
Row Col Value
0 0 11
0 1 18
1 0 20
1 1 24

Transpose of A:
Dimensions: 2 x 2
Nonzero terms: 3
Row Col Value
0 0 2
1 0 3
1 1 4

Transpose of B:
Dimensions: 2 x 2
Nonzero terms: 3
Row Col Value
0 0 -2
0 1 5
1 1 6

Copy of A:
Dimensions: 2 x 2
Nonzero terms: 3
Row Col Value
0 0 2
0 1 3
1 1 4

Assigned Matrix:
Dimensions: 2 x 2
Nonzero terms: 3
Row Col Value
0 0 2
0 1 3
1 1 4

Program closed!
```

### 結論

這次程式透過兩個具有共同頭節點的環狀鏈結串列儲存稀疏矩陣，可以讓同一個元素依照row及col兩種不同的順序進行走訪，不需要建立兩份相同的資料。

由於稀疏矩陣只需要儲存非零元素，因此與一般二維陣列相比，可以減少大量數值為0的元素所占用的空間。

同時使用 append() 將節點直接加入串列尾端，避免每次新增節點時都需要重新走訪鏈結串列，並且在矩陣加法、減法及乘法的結果為0時不建立節點，來減少不必要的記憶體使用。

最後使用 Available List 回收不再使用的節點，讓這些節點可以重複利用，減少重新配置及釋放記憶體的次數。

## 申論及開發報告

### 選擇環狀鏈結串列的原因

不需要預先決定非零元素的儲存數量，可以自由調整儲存空間的大小，並且透過共同的head判斷鏈結串列是否為空及是否走訪完成。

與之前的二元搜尋樹不同，二元搜尋樹是透過數值大小決定節點所在的位置，而這次的稀疏矩陣則是透過row及col決定節點的排列順序。

### 選擇使用兩個鏈結串列的原因

如果只使用一個鏈結串列，雖然可以完成矩陣加法及減法，但是在進行矩陣乘法時，需要不斷尋找矩陣B中位於相同欄的元素。

因此這次讓每一個節點具有rowLink及colLink，分別按照列及欄的順序排列，在進行矩陣乘法時，可以直接使用第一個矩陣的rowLink及第二個矩陣的colLink計算內積。

同時在進行矩陣轉置時，也可以直接透過colLink走訪所有節點，避免重新排序。

### 選擇使用 rowTail 的原因

在作業三新增尾端節點時，需要從head開始走訪整個鏈結串列，直到找到最後一個節點才能進行新增，因此時間複雜度為 $O(n)$。

這次使用rowTail記錄最後一個節點的位置，讓每次新增節點時，只需要修改尾端節點的指標及rowTail的位置，就可以完成新增節點的功能。

因此將原本新增尾端節點的時間複雜度從 $O(n)$ 降低為 $O(1)$。

### 選擇使用 Available List 的原因

這次作業要求在矩陣解構時，將所有不再使用的節點放回 Available List，而不是直接使用delete釋放。

當下次需要新增節點時，可以優先使用 Available List 回收的節點，減少new及delete的執行次數，提高節點的重複使用率。

最後在程式結束時，再統一釋放 Available List 中剩餘的節點。

### 開發過程遇到的問題

**兩個鏈結指標的使用問題**

在之前的作業中，一個節點只需要使用link指向下一個節點，但是這次的稀疏矩陣需要使用rowLink及colLink兩個指標，而且兩個指標需要按照不同的順序連接。

為了避免新增節點時需要同時修改兩個鏈結串列，導致節點連接關係變得複雜，因此將新增節點及建立欄串列分成兩個不同的函式。

首先透過 append() 建立rowLink，再透過 rebuildColumns() 建立colLink，使程式的執行順序比較容易理解。

**環狀鏈結串列的走訪問題**

之前的二元搜尋樹是透過nullptr判斷是否已經到達最後一個節點，但是環狀鏈結串列的最後一個節點會重新指向head。

因此如果使用：

```cpp
while (p != nullptr)
```

就可能造成無限迴圈。

需要將走訪條件改為：

```cpp
while (p != head)
```

才能正確判斷鏈結串列是否已經走訪完成。

**回收節點的指標問題**

在回收節點時，由於 release() 會修改節點原本的rowLink，使其指向 Available List，因此不能直接回收節點後再透過rowLink移動至下一個節點。

需要先使用next記錄下一個節點的位置：

```cpp
Node* next = p->rowLink;

pool().release(p);

p = next;
```

這樣才能避免原本的節點連接關係遺失，並且正確回收所有節點。

**矩陣乘法的索引判斷問題**

矩陣加法及減法只需要比較兩個元素的row及col是否相同，但是矩陣乘法並不是將相同位置的元素直接相乘。

矩陣乘法需要將第一個矩陣的col與第二個矩陣的row進行比較，如果兩個索引相同，才可以將數值相乘並累加。

因此使用：

```cpp
if (p->col < q->row) {

    p = p->rowLink;
}

else if (p->col > q->row) {

    q = q->colLink;
}

else {

    sum += p->value * q->value;

    p = p->rowLink;

    q = q->colLink;
}
```

透過這個方式，可以避免需要走訪矩陣中所有數值為0的位置，同時正確計算第一個矩陣的列與第二個矩陣的欄之間的內積。
