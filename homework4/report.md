41143268

作業四

解題說明
這次作業使用C++來實作稀疏矩陣（Sparse Matrix）的運算。由於稀疏矩陣中有大量的元素為0，因此不需要使用二維陣列儲存所有元素，只需要儲存非零元素即可。透過有共同頭節點的兩個環狀鏈結串列來建立矩陣，每個節點具有row、col、value、rowLink及colLink五個欄位，而row存元素所在的列，col存元素所在的欄，value存元素的數值，rowLink及colLink分別存放依列及依欄排列的下一個節點位置。

這次作業實現矩陣的輸入、輸出、複製建構子、指定運算子、解構子、加法、減法、乘法及轉置等功能，同時使用 Available List 回收不再使用的節點。
解題策略
首先建立 Node 類別，用來儲存矩陣中非零元素的位置、數值及兩個鏈結指標。接著建立 Matrix 類別，透過head建立兩個環狀鏈結串列，並另外建立dimensions節點儲存矩陣的列數及欄數，使用rowTail記錄依列排列串列的最後一個節點。

輸入時先將非零元素按照row由小到大排列，若row相同則按照col由小到大排列，利用 append() 將節點加入串列尾端，再透過 rebuildColumns() 建立第二個依col排列的環狀串列。

加法及減法透過兩個指標比較矩陣元素的位置，若位置相同則將數值相加或相減，若運算結果為0則不建立節點。乘法透過第一個矩陣的rowLink及第二個矩陣的colLink計算內積，轉置則利用colLink走訪並交換原本的row及col。最後使用 Available List 回收不再使用的節點，讓後續的矩陣運算可以重複利用這些節點。
程式實作
以下為主要程式碼：
1. Node 節點
建立 Node 類別儲存稀疏矩陣中的非零元素，並透過rowLink及colLink將同一個節點連接到兩個不同排列順序的鏈結串列。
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
2. 建立環狀鏈結串列
建立一個共同的 Header Node，並讓head的rowLink及colLink都指向自己，代表目前兩條鏈結串列沒有任何資料。另外建立dimensions節點儲存矩陣的尺寸，讓rowTail指向head，並將非零元素數量terms設為0。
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
假設有一個稀疏矩陣：
\[
A=\begin{bmatrix}
0&5&0\\
3&0&0\\
0&2&7
\end{bmatrix}
\]
此矩陣只需要建立4個非零元素節點，兩條環狀鏈結串列的排列方式如下：
dimensions = (3,3)

Row List (rowLink):
head -> (0,1,5) -> (1,0,3) -> (2,1,2) -> (2,2,7) -> head

Column List (colLink):
head -> (1,0,3) -> (0,1,5) -> (2,1,2) -> (2,2,7) -> head
兩條串列使用的是同一批節點，只是連接的順序不同。這裡使用自訂範例說明第6題的雙環狀串列結構。
3. 新增節點
新增元素時，先判斷其數值是否為0，如果是0則不需要建立節點。

接著透過 acquire() 從 Available List 取得節點，設定row、col及value。因為輸入及運算結果已經依照row及col的順序排列，所以可以透過rowTail直接將新節點加入列串列尾端，不需要每次都從head開始尋找。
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
4. 建立欄環狀鏈結串列
append() 只建立依row排列的串列，因此需要透過 rebuildColumns() 建立依col排列的串列。

使用兩個vector分別記錄每一欄的第一個節點及最後一個節點，接著走訪rowLink，依照每個節點的col將節點連接起來。最後將各欄按照col由小到大連接，並使最後一個節點的colLink指回head。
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
使用vector的目的是暫時記錄各欄節點的位置，並不是使用陣列儲存稀疏矩陣中的所有數值。當函式結束後，這兩個vector就會被釋放。
5. 矩陣輸入
利用運算子多載實現 cin >> A 的功能。第一行輸入矩陣的列數及欄數，後面每一行輸入一組row、col、value，並使用 -1 -1 0 代表輸入結束。

在新增節點前，先檢查座標是否超出矩陣範圍，並檢查輸入是否按row及col由小到大排列，避免相同位置重複輸入或破壞串列的排列順序。先將輸入存放在暫時矩陣temp中，成功輸入後才將資料交給原矩陣。
friend istream& operator>>(istream& is, Matrix& m) {
    string line;
    int r, c;

    if (!getline(is >> ws, line)) {
        return is;
    }

    stringstream dims(line);

    if (!(dims >> r >> c) || r < 0 || c < 0) {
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
這裡使用從0開始的列及欄索引，也支援以檔案結尾（EOF）結束輸入。
6. 矩陣輸出
利用 operator<< 輸出矩陣的尺寸、非零元素數量及每個節點的三元組。因為rowLink已經依照row及col排列，因此只需要走訪列串列，不需要另外排序或建立二維陣列。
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
7. 複製建構子
複製矩陣時，先建立與原本矩陣相同尺寸的空矩陣，接著走訪原本矩陣的所有非零節點，利用 append() 建立新的節點並複製資料，最後建立欄串列。

這種方式稱為深層複製（Deep Copy），讓兩個矩陣擁有各自的節點，不會因為其中一個矩陣被修改或回收而影響另一個矩陣。
Matrix(const Matrix& a)
    : Matrix(a.rows(), a.cols()) {

    Node* p = a.head->rowLink;

    while (p != a.head) {
        append(p->row, p->col, p->value);

        p = p->rowLink;
    }

    rebuildColumns();
}
8. 指定運算子
先確認目前物件與來源物件是否相同，防止自己指定給自己。接著透過複製建構子建立暫時矩陣temp，利用 swapState() 將目前矩陣與temp的資料交換。

當函式結束時temp會自動執行解構子，將目前矩陣原本的節點放回 Available List。
const Matrix& operator=(const Matrix& a) {
    if (this != &a) {
        Matrix temp(a);

        swapState(temp);
    }

    return *this;
}
void swapState(Matrix& other) {
    swap(head, other.head);
    swap(dimensions, other.dimensions);
    swap(rowTail, other.rowTail);
    swap(terms, other.terms);
}
9. 解構子
從head的rowLink開始走訪所有非零節點，每次回收節點前先記錄下一個節點的位置，再利用 release() 將目前節點放回 Available List，最後回收head及dimensions。

因為列串列及欄串列使用同一批節點，所以只需要走訪其中一條串列進行回收，避免相同節點被回收兩次。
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
10. 矩陣加法
矩陣加法必須在兩個矩陣的列數及欄數相同時才能進行。

根據矩陣加法公式：
\[
C_{ij}=A_{ij}+B_{ij}
\]
使用兩個指標p及q分別走訪矩陣A及矩陣B，透過 before() 比較目前節點的位置。如果A的位置較前面，則直接加入A的節點；如果B的位置較前面，則加入B的節點。如果兩個節點的位置相同，就將數值相加。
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
因為矩陣加法及減法的執行方式相同，所以使用 combine() 實現兩個功能，利用sign決定第二個矩陣的數值是正數或相反數。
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

            result.append(p->row, p->col, p->value);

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
矩陣加法只需要將sign設為1，再呼叫 combine()。
Matrix operator+(const Matrix& b) const {
    return combine(b, 1);
}
若兩個位置相同的元素相加後為0，則 append() 不會建立該節點。
11. 矩陣減法
矩陣減法與加法的方式相同，只需要將矩陣B的元素改成相反數，再與矩陣A進行加法。
\[
C_{ij}=A_{ij}-B_{ij}
\]
因此只需要將sign設為-1，再使用相同的 combine() 函式即可。
Matrix operator-(const Matrix& b) const {
    return combine(b, -1);
}
12. 矩陣乘法
矩陣乘法需要先確認矩陣A的欄數是否等於矩陣B的列數。如果A為 $r\times s$ 的矩陣，而B為 $s\times c$ 的矩陣，則結果會是一個 $r\times c$ 的矩陣。

根據矩陣乘法公式：
\[
C_{ij}=\sum_{k=0}^{s-1}A_{ik}B_{kj}
\]
使用aStart及aEnd記錄矩陣A目前這一列的起點及結束位置，再使用bStart及bEnd記錄矩陣B目前這一欄的起點及結束位置。

透過p->col及q->row比較兩個元素的中間索引，如果索引相同，就將兩個數值相乘並累加至sum；如果不同，就將索引較小的指標移動至下一個節點。計算完成後，利用 append() 將非零結果加入矩陣。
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
例如：
\[
\begin{bmatrix}2&3\\0&4\end{bmatrix}
\begin{bmatrix}-2&0\\5&6\end{bmatrix}
=
\begin{bmatrix}11&18\\20&24\end{bmatrix}
\]
其中結果矩陣的第0列第0欄為：
\[
C_{00}=2\times(-2)+3\times5=11
\]
由於稀疏矩陣不儲存0，因此只需要比較非零節點，不需要另外計算與0相乘的項目。
13. 矩陣轉置
矩陣轉置的方式是將每一個元素的row及col交換，同時交換矩陣本身的列數及欄數。
\[
(A^T)_{ji}=A_{ij}
\]
因為原本的colLink是按照col再按照row排列，交換row及col後，剛好符合新矩陣的列串列順序，因此可直接使用 append() 將節點依序加入結果矩陣。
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
14. Available List
當需要新增節點時，先檢查freeHead是否為nullptr。如果 Available List 沒有可以使用的節點，才使用new配置記憶體，否則直接取出可用串列的第一個節點並清除其原本的資料。
Node* acquire() {
    if (freeHead == nullptr) {
        return new Node();
    }

    Node* p = freeHead;

    freeHead = p->rowLink;

    *p = Node();

    return p;
}
當回收節點時，不直接使用delete，而是透過rowLink將節點接至 Available List 的第一個節點，供下次新增時使用。
void release(Node* p) {
    p->rowLink = freeHead;

    p->colLink = nullptr;

    freeHead = p;
}
最後透過 Pool 的解構子，在程式結束時將 Available List 中的節點逐一釋放，避免剩餘節點一直占用記憶體。
~Pool() {
    while (freeHead != nullptr) {
        Node* p = freeHead;

        freeHead = p->rowLink;

        delete p;
    }
}
效能分析
假設矩陣A有 $n$ 個非零元素，矩陣B有 $m$ 個非零元素，矩陣A的尺寸為 $r\times c$。進行乘法時，假設矩陣B的尺寸為 $c\times d$，矩陣A有 $p$ 個非空列，而矩陣B有 $q$ 個非空欄。以下假設每次整數運算及指標操作的時間為常數。
1. 鏈結串列及基本功能時間複雜度
功能	時間複雜度	說明
Constructor	$O(1)$	只需要建立共同標頭及尺寸節點
append	$O(1)$	使用rowTail直接加入尾端
rebuildColumns	$O(n+c)$	走訪所有非零元素，再依序連接所有欄
before	$O(1)$	只需要比較兩個節點的row及col
swapState	$O(1)$	交換固定數量的指標及變數
acquire	$O(1)$	取得 Available List 第一個節點或建立新節點
release	$O(1)$	將節點接至 Available List 第一個節點
operator>>	$O(k+c+n_{old}+1)$	假設輸入有k組三元組，建立欄串列後回收原矩陣的舊節點
operator<<	$O(n+1)$	走訪所有非零節點並輸出資料
Copy Constructor	$O(n+c+1)$	逐一複製節點，再建立欄串列
Assignment Operator	$O(n+n_{old}+c+1)$	複製新資料、交換指標及回收舊資料
Destructor	$O(n+1)$	逐一回收非零節點、標頭及尺寸節點
其中 $n_{old}$ 為原本矩陣的非零元素數量。輸入與輸出分析以每組三元組的資料長度為固定範圍考慮。
2. 矩陣加法
時間複雜度：
\[
O(n+m+c+1)
\]
與作業三的多項式加法不同，這次兩個矩陣的節點原本就按照row及col排列，因此只需要使用兩個指標從頭走訪到尾端，不需要每次新增節點時重新搜尋插入位置。

走訪兩個矩陣最多需要 $n+m$ 次節點移動，接著建立結果矩陣的欄串列需要走訪結果節點及矩陣的欄數，因此時間複雜度為：
\[
O(n+m+c+1)
\]
空間複雜度：
\[
O(n+m+c+1)
\]
最壞情況下，兩個矩陣的非零元素位置都不同，因此最多需要 $n+m$ 個結果節點。建立欄串列時另外使用兩個大小為c的vector，因此暫時額外空間為 $O(c)$。
3. 矩陣減法
時間複雜度：
\[
O(n+m+c+1)
\]
減法的執行方式與加法相同，只有矩陣B的元素需要乘上-1，因此時間複雜度相同。

空間複雜度：
\[
O(n+m+c+1)
\]
4. 矩陣乘法
時間複雜度：
\[
O(n+qn+pm+d+1)
\]
矩陣乘法需要將A的每一個非空列與B的每一個非空欄計算內積。

矩陣A的非零節點在與B的各個非空欄比較時，最多走訪q次，因此最多需要 $qn$ 次節點處理。

矩陣B的非零節點在與A的各個非空列比較時，最多走訪p次，因此最多需要 $pm$ 次節點處理。

另外，還需要走訪矩陣A的各列邊界及建立結果矩陣的欄串列，所以總時間複雜度為：
\[
O(n+qn+pm+d+1)
\]
當兩個矩陣都有非零元素時，也可以寫成 $O(qn+pm+d)$。

空間複雜度：
\[
O(pq+d+1)
\]
最壞情況下，每一個非空列都可以與每一個非空欄產生非零結果，因此結果最多有 $pq$ 個非零元素。建立欄串列時需要 $O(d)$ 的暫時空間。
5. 矩陣轉置
時間複雜度：
\[
O(n+r+1)
\]
只需要依照原本的colLink走訪所有非零元素，再將每一個節點的row及col交換。轉置後矩陣有r個欄，因此建立新的欄串列需要 $O(n+r)$ 的時間。

空間複雜度：
\[
O(n+r+1)
\]
轉置不會改變非零元素數量，因此結果矩陣需要n個非零節點，建立欄串列則需要 $O(r)$ 的暫時空間。
6. 與二維陣列及原本做法的比較
比較項目	一般二維陣列	本次稀疏矩陣
矩陣A資料儲存	$O(rc)$	$O(n+1)$
同尺寸矩陣加法	$O(rc)$	$O(n+m+c+1)$
同尺寸矩陣減法	$O(rc)$	$O(n+m+c+1)$
矩陣乘法	$O(rcd)$	$O(n+qn+pm+d+1)$
矩陣轉置	$O(rc)$	$O(n+r+1)$
當矩陣中的非零元素數量遠小於列數及欄數的乘積時，稀疏矩陣可以減少需要儲存及走訪的元素。但是每個節點還需要額外儲存row、col及兩個指標，因此不代表所有矩陣使用鏈結串列都會比較節省記憶體。

以上空間分析包含運算結果及暫時建立的vector，但不包含其他已存在的矩陣及共用的 Available List。Available List 所保留的空間取決於之前回收且尚未重新使用的節點數量，因此回收並不代表記憶體會立即歸還。
測試與驗證
測試案例
使用以下兩個矩陣測試功能選單：
\[
A=\begin{bmatrix}2&3\\0&4\end{bmatrix},
\quad
B=\begin{bmatrix}-2&0\\5&6\end{bmatrix}
\]
測試案例	測試功能	輸入	預期輸出	實際輸出
測試一	矩陣輸入及輸出	A、B	A及B均為2×2，各有3個非零元素	A及B均為2×2，各有3個非零元素
測試二	矩陣加法	A+B	(0,1,3)、(1,0,5)、(1,1,10)	(0,1,3)、(1,0,5)、(1,1,10)
測試三	矩陣減法	A-B	(0,0,4)、(0,1,3)、(1,0,-5)、(1,1,-2)	(0,0,4)、(0,1,3)、(1,0,-5)、(1,1,-2)
測試四	矩陣乘法	A*B	(0,0,11)、(0,1,18)、(1,0,20)、(1,1,24)	(0,0,11)、(0,1,18)、(1,0,20)、(1,1,24)
測試五	矩陣轉置	A.Transpose()	(0,0,2)、(1,0,3)、(1,1,4)	(0,0,2)、(1,0,3)、(1,1,4)
測試六	矩陣轉置	B.Transpose()	(0,0,-2)、(0,1,5)、(1,1,6)	(0,0,-2)、(0,1,5)、(1,1,6)
測試七	Copy Constructor	Matrix C(A)	C的內容與A相同	C的內容與A相同
測試八	Assignment Operator	C=A	C的內容與A相同	C的內容與A相同
測試二中的第0列第0欄為 $2+(-2)=0$，因此結果中不會儲存該位置的節點，可以驗證 append() 忽略零元素的功能。
編譯與執行指令
將完整程式儲存為main.cpp，可透過MinGW的g++進行編譯及執行：
g++ -std=c++11 -Wall -Wextra -pedantic main.cpp -o homework4.exe
.\homework4.exe
程式已使用g++的C++11模式編譯，並以等效的完整程式測試功能選單1至10及正常離開。上方為適合在Windows PowerShell重新執行的指令。
測試輸入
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
預期執行結果
以下為本次測試輸出中的主要運算結果，省略重複出現的功能選單。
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
結論
這次程式透過兩個具有共同頭節點的環狀鏈結串列儲存稀疏矩陣，讓同一個非零元素可以按照列及欄的順序走訪，不需要建立兩份相同的資料。與一般二維陣列相比，不需要為數值為0的位置建立節點，可以減少稀疏矩陣的儲存空間。

透過 append() 直接將資料加入串列尾端，避免每次新增節點都需要重新尋找插入位置。同時使用兩個指標來實現矩陣加法、減法及乘法，使不需要運算的零元素可以直接被跳過。最後使用 Available List 回收不再使用的節點，讓節點可以重複利用，減少new及delete的執行次數。
申論及開發報告
選擇環狀鏈結串列的原因
與之前使用二元搜尋樹的方式不同，稀疏矩陣並不需要透過數值大小決定節點的左右子樹，而是需要根據row及col決定節點的排列順序。

使用環狀鏈結串列不需要預先決定非零元素的儲存數量，並且能夠使用共同的head判斷串列是否為空及是否走訪完成。
選擇使用兩個鏈結串列的原因
如果只使用單一的鏈結串列，雖然可以完成矩陣的加法及減法，但進行矩陣乘法時，需要不斷尋找矩陣B位於同一欄的元素。

這次讓每個節點擁有rowLink及colLink，讓矩陣可以分別按照列及欄的順序走訪，進行乘法時可以直接使用兩個指標計算內積，同時也能利用colLink完成矩陣轉置。
選擇使用 rowTail 的原因
在作業三新增尾端節點時，需要從head開始走訪整條鏈結串列，直到找到最後一個節點才能進行新增，時間複雜度為 $O(n)$。

這次另外使用rowTail記錄最後一個節點的位置，因此新增節點時只需要修改rowTail及相關指標，就能完成插入，時間複雜度降低為 $O(1)$。由於輸入及各項運算的結果已經依照位置排列，因此不需要再尋找插入位置。
選擇使用 Available List 的原因
根據題目要求，解構矩陣時需要將所有節點放回 Available List，而不是直接刪除節點。

當下次需要新增節點時，可以優先使用 Available List 中已回收的節點，減少new及delete的執行次數。所有Matrix物件共用同一個Pool，最後再透過Pool的解構子釋放已回收的記憶體。
開發過程遇到的問題
兩個指標的連接順序問題

這次的節點具有rowLink及colLink兩個指標，與作業三只有一個link的節點不同。新增節點時需要先確保列串列連接正確，再根據欄的位置建立第二條串列。

為了避免在每次插入時同時修改兩條串列而使連接的順序變得複雜，將新增節點與建立欄串列拆成 append() 及 rebuildColumns() 兩個函式，使程式的執行順序比較容易理解。

環狀串列走訪及解構問題

之前的二元搜尋樹是透過nullptr判斷是否到達最後一個節點，但環狀鏈結串列的最後一個節點會指回head，因此走訪條件必須改成 p != head，否則會一直在串列中循環。

此外，在解構矩陣時，因為 release() 會修改節點的rowLink，所以必須先使用next記錄下一個節點的位置，再回收目前節點，避免失去原本的節點連接關係。

矩陣乘法的位置判斷問題

矩陣加減法需要比對兩個元素的row及col是否相同，但矩陣乘法需要比較的是第一個矩陣的col與第二個矩陣的row，而不是比較兩個元素的位置是否完全相同。

透過aStart、aEnd、bStart及bEnd記錄目前處理的列與欄的範圍，並逐一比較p->col與q->row，才能正確計算內積，避免走訪到下一列或下一欄的節點。
