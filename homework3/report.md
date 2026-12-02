# 41143268

作業三

## 解題說明
這次作業使用C++來做多項式加法，透過有頭節點的環狀鏈結串列來創建三個欄位coef、exp跟下一個節點的link，而coef存多項式的係數，exp存多項式的指數，來實現輸入、輸出、複製建構子、指定運算子、解構子、加法、減法、乘法及代入求值等功能，同時使用 Available List 回收不再使用的節點。
### 解題策略
1. 建立 ChainNode 類別，用來儲存節點的資料及下一個節點的位置。
2. 建立 Chain 類別，實現環狀鏈結串列的新增、刪除及走訪功能。
3. 建立 ChainIterator 類別，方便逐一取得鏈結串列中的資料。
4. 建立 Polynomial 類別，實現多項式的加法、減法、乘法及代入求值。
5. 當新增的項目具有相同指數時，直接將係數相加，若係數為零則刪除該節點。
6. 使用 Available List 回收已刪除的節點，減少重複配置記憶體的次數。
## 程式實作

以下為主要程式碼：

### 1. ChainNode 節點

使用 template 讓節點可以儲存不同型態的資料，並透過 link 指向下一個節點。

```cpp
template<class T>
class ChainNode{
    public:
        T data;
        ChainNode<T>* link;

        ChainNode(){
            link = nullptr;
        }
};
```

### 2. 建立環狀鏈結串列

建立一個 Header Node，並讓 head 的 link 指向自己，代表目前鏈結串列沒有任何資料。

```cpp
Chain(){
    head = getNode();
    head->link = head;
}
```

### 3. 新增節點

從 head 開始尋找最後一個節點，再將新的節點接到鏈結串列的尾端。

```cpp
void insertTail(const T& data){
    ChainNode<T>* newNode = getNode();

    newNode->data = data;
    newNode->link = head;

    ChainNode<T>* temp = head;

    while(temp->link != head){
        temp = temp->link;
    }

    temp->link = newNode;
}
```

### 4. 刪除節點

先確認鏈結串列是否為空，再尋找最後一個節點的前一個節點，修改其 link 並回收最後一個節點。

```cpp
void deleteTail(){
    if(isEmpty()){
        return;
    }

    ChainNode<T>* temp = head;

    while(temp->link->link != head){
        temp = temp->link;
    }

    ChainNode<T>* current = temp->link;

    temp->link = head;

    returnNode(current);
}
```

### 5. ChainIterator

利用運算子多載，讓 Iterator 可以取得目前節點的資料，以及移動至下一個節點。

```cpp
T& operator*(){
    return current->data;
}

ChainIterator<T>& operator++(){
    current = current->link;
    return *this;
}
```

### 6. 新增多項式項目

新增項目時，先尋找是否存在相同的指數。

若指數相同則將係數相加，若係數相加後為零，則刪除該項目。若沒有相同的指數，則按照指數由大到小的順序插入。

```cpp
void newTerm(T coef, int exp){
    if(coef == 0){
        return;
    }

    int pos = 0;

    typename Chain<Term<T>>::iterator temp = poly.Begin();
    typename Chain<Term<T>>::iterator end = poly.End();

    while(temp != end){

        if((*temp).exp == exp){
            (*temp).coef = (*temp).coef + coef;

            if((*temp).coef == 0){
                poly.deletePos(pos);
            }

            return;
        }

        if((*temp).exp < exp){
            break;
        }

        ++temp;

        pos = pos + 1;
    }

    Term<T> newData;

    newData.coef = coef;
    newData.exp = exp;

    poly.insertPos(pos, newData);
}
```

### 7. 多項式加法

先將多項式 A 的所有項目加入 result，再將多項式 B 的所有項目加入 result，透過 newTerm() 合併相同指數的項目。

```cpp
Polynomial<T> operator+(const Polynomial<T>& b) const{
    Polynomial<T> result;

    typename Chain<Term<T>>::iterator temp = poly.Begin();
    typename Chain<Term<T>>::iterator end = poly.End();

    while(temp != end){
        result.newTerm((*temp).coef, (*temp).exp);

        ++temp;
    }

    temp = b.poly.Begin();
    end = b.poly.End();

    while(temp != end){
        result.newTerm((*temp).coef, (*temp).exp);

        ++temp;
    }

    return result;
}
```

### 8. 多項式減法

多項式減法與加法的方式相同，只需要將多項式 B 的係數改成相反數，再加入 result。

```cpp
Polynomial<T> operator-(const Polynomial<T>& b) const{
    Polynomial<T> result;

    typename Chain<Term<T>>::iterator temp = poly.Begin();
    typename Chain<Term<T>>::iterator end = poly.End();

    while(temp != end){
        result.newTerm((*temp).coef, (*temp).exp);

        ++temp;
    }

    temp = b.poly.Begin();
    end = b.poly.End();

    while(temp != end){
        result.newTerm(-(*temp).coef, (*temp).exp);

        ++temp;
    }

    return result;
}
```

### 9. 多項式乘法

使用兩層 while 迴圈，將多項式 A 的每一項與多項式 B 的每一項相乘。

根據多項式乘法公式：

$$
(ax^m)(bx^n)=abx^{m+n}
$$

將係數相乘、指數相加，再透過 newTerm() 合併相同指數的項目。

```cpp
Polynomial<T> operator*(const Polynomial<T>& b) const{
    Polynomial<T> result;

    typename Chain<Term<T>>::iterator tempA = poly.Begin();
    typename Chain<Term<T>>::iterator endA = poly.End();

    while(tempA != endA){

        typename Chain<Term<T>>::iterator tempB = b.poly.Begin();
        typename Chain<Term<T>>::iterator endB = b.poly.End();

        while(tempB != endB){

            T coef;
            int exp;

            coef = (*tempA).coef * (*tempB).coef;
            exp = (*tempA).exp + (*tempB).exp;

            result.newTerm(coef, exp);

            ++tempB;
        }

        ++tempA;
    }

    return result;
}
```

### 10. 多項式代入求值

將使用者輸入的 x 代入多項式，利用 pow() 計算每一項的次方，再將所有項目的結果相加。

$$
P(x)=\sum_{i=1}^{n}c_ix^{e_i}
$$

```cpp
float Evaluate(float x) const{
    float result = 0;

    typename Chain<Term<T>>::iterator temp = poly.Begin();
    typename Chain<Term<T>>::iterator end = poly.End();

    while(temp != end){
        result = result + (*temp).coef * pow(x, (*temp).exp);

        ++temp;
    }

    return result;
}
```
### 11. Available List

當需要新增節點時，先檢查 Available List 是否存在可以使用的節點。

如果沒有可使用的節點，才使用 new 配置記憶體。

```cpp
ChainNode<T>* getNode(){
    ChainNode<T>* newNode;

    if(available == nullptr){
        newNode = new ChainNode<T>;
    }
    else{
        newNode = available;
        available = available->link;
    }

    newNode->link = nullptr;

    return newNode;
}
```

當刪除節點時，不直接使用 delete，而是將節點放回 Available List，供下次新增時使用。

```cpp
void returnNode(ChainNode<T>* temp){
    temp->link = available;
    available = temp;
}
```
## 效能分析

假設多項式 A 有 $n$ 個項目，多項式 B 有 $m$ 個項目。

### 1. 鏈結串列時間複雜度

| 功能 | 時間複雜度 | 說明 |
|------|------------|------|
| insertHead | $O(1)$ | 直接將節點插入第一個資料節點，每次呼叫只執行一次，所以O(1) |
| insertTail | $O(n)$ | 需要每個節點都走訪一次，所以是O(n) |
| insertPos | $O(n)$ | 需要計算節點數量及尋找位置 |
| deleteHead | $O(1)$ | 直接刪除第一個資料節點，每次呼叫只執行一次，所以O(1) |
| deleteTail | $O(n)$ | 需要尋找最後一個節點的前一個節點 |
| deletePos | $O(n)$ | 需要尋找指定位置 |
| size | $O(n)$ | 需要走訪所有節點 |
| clear | $O(n)$ | 逐一刪除所有資料節點 |
| getNode | $O(1)$ | 從 Available List 的第一個資料節點取得節點 |
| returnNode | $O(1)$ | 將節點放回 Available List 第一個資料節點 |

時間複雜度：

### 2. 多項式加法

時間複雜度：

$$
O((n+m)^2)
$$

需要走訪兩個多項式，共有 $n+m$ 個項目。

每次呼叫 newTerm() 時，最壞情況下需要走訪目前結果中的所有節點，因此時間複雜度為：

$$
O((n+m)\times(n+m))=O((n+m)^2)
$$

空間複雜度：

$$
O(n+m)
$$

最壞情況下，兩個多項式沒有任何相同的指數，因此結果最多具有 $n+m$ 個項目。

### 3. 多項式減法

時間複雜度：

$$
O((n+m)^2)
$$

減法的執行方式與加法相同，只有第二個多項式的係數需要改為相反數。

空間複雜度：

$$
O(n+m)
$$

### 4. 多項式乘法

時間複雜度：

$$
O(n^2m^2)
$$

多項式乘法需要使用兩層迴圈，將多項式 A 的每一項與多項式 B 的每一項相乘，因此總共需要執行：

$$
n\times m
$$

次乘法。

每次乘法完成後，需要呼叫 newTerm() 尋找插入位置及合併相同指數的項目。

最壞情況下，結果可能有 $nm$ 個不同指數的項目，因此時間複雜度為：

$$
O(nm\times nm)=O(n^2m^2)
$$

空間複雜度：

$$
O(nm)
$$

最壞情況下，所有乘法結果的指數皆不同，因此最多需要 $nm$ 個節點儲存結果。

### 5. 多項式代入求值

時間複雜度：

$$
O(n)
$$

需要走訪多項式中的所有項目，並計算每個項目的結果。此處假設每次 pow() 運算的成本為常數。

空間複雜度：

$$
O(1)
$$

只需要使用固定數量的變數及 Iterator 儲存計算結果，不需要額外建立節點。
## 測試與驗證
### 測試案例
| 測試案例 | 測試功能 | 輸入 | 預期輸出 | 實際輸出 |
|----------|----------|------|----------|----------|
| 測試一 | 多項式加法 | $A=3x^2+2x+1,\ B=2x+4$ | $3x^2+4x+5$ | $3x^2+4x+5$ |

### 編譯與執行指令
```shell
D:\code\C++> cmd /C "set "DEBUGINFOD_URLS=" && c:\Users\awer1\.vscode\extensions\ms-vscode.cpptools-1.35.6-win32-x64\debugAdapters\bin\WindowsDebugLauncher.exe --stdin=Microsoft-MIEngine-In-0pftfqyz.xud --stdout=Microsoft-MIEngine-Out-pb5ckxjn.sva --stderr=Microsoft-MIEngine-Error-4c2sajpm.a2m --pid=Microsoft-MIEngine-Pid-fsvyw1nc.hml --dbgExe=C:\mingw64\bin\gdb.exe --interpreter=mi " 
```
### 預期執行結果
```text
Input Polynomial A: 3 3 2 2 1 1 0
Input Polynomial B: 2 2 1 4 0

A = 3 3 2 2 1 1 0
B = 2 2 1 4 0
A + B = 3 3 2 4 1 5 0
A - B = 2 3 2 -3 0
A * B = 4 6 3 16 2 10 1 4 0

Input x: 2
A(x) = 17
B(x) = 8

Copy A = 3 3 2 2 1 1 0
D = B: 2 2 1 4 0
```
### 結論
這程式透過環狀鏈結串列儲存多項式，可以自由決定陣列大小，並且使用 newTerm() 合併相同指數的項目的同時刪除係數為零的節點來避免運行多項式的加法、減法、乘法及代入求值功能時出錯，同時減少記憶體的消耗，後面又寫了Available List 回收節點的功能，讓節點可以重複利用，又更進一步減少記憶體的消耗。
## 申論及開發報告
### 選擇環狀鏈結串列的原因
不需要預先決定儲存空間，可以自由調整空間大小，新增與刪除節點較方便。
### 選擇使用 ChainIterator 的原因
如果直接使用節點指標走訪鏈結串列，需要不斷存取節點的 data 及 link。
使用 ChainIterator 後，可以透過運算子多載取得目前的資料，以及移動至下一個節點。
### 選擇使用 Available List 的原因
加分題目，Available List 可以將不再使用的節點暫時保留下來，當需要新增節點時，優先使用Available List回收的節點。
這種設計可以減少 new 和 delete 的執行次數，提高節點的重複使用率。

### 開發過程遇到的問題
**指標運算子（->）的使用問題**
在撰寫鏈結串列的過程中，由於一開始不太理解 `->` 運算子的意思，因此在新增及刪除節點時，經常將指標的指向關係及指定運算的左右順序寫反，導致節點連接錯誤。
一開始不清楚這兩行程式碼的執行順序，經常先修改 `temp->link`，再修改 `newNode->link`，導致原本的節點連接關係遺失。
後來透過上委搜尋鏈結串列的作用，逐步確認每個指標所指向的位置，才理解 `->` 是透過指標存取物件內部成員的運算子。
