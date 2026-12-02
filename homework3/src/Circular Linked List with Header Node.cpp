
#include <iostream>
#include <cmath>
using namespace std;


// ChainNode


template<class T>
class ChainNode{
    public:
        T data;
        ChainNode<T>* link;

        ChainNode(){
            link = nullptr;
        }
};


// ChainIterator


template<class T>
class ChainIterator{
    private:
        ChainNode<T>* current;

    public:
        ChainIterator(ChainNode<T>* node){
            current = node;
        }

        T& operator*(){
            return current->data;
        }

        ChainIterator<T>& operator++(){
            current = current->link;
            return *this;
        }

        bool operator!=(const ChainIterator<T>& other){
            return current != other.current;
        }

        bool operator==(const ChainIterator<T>& other){
            return current == other.current;
        }
};


// Chain


template<class T>
class Chain{
    private:
        ChainNode<T>* head;

        // Available List
        static ChainNode<T>* available;

        // 取得使用的節點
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

        // 將節點放回 Available List
        void returnNode(ChainNode<T>* temp){
            temp->link = available;
            available = temp;
        }

    public:
        typedef ChainIterator<T> iterator;

        // 建構子
        Chain(){
            head = getNode();
            head->link = head;
        }

        // 複製建構子
        Chain(const Chain<T>& other){
            head = getNode();
            head->link = head;

            ChainNode<T>* temp = other.head->link;

            while(temp != other.head){
                insertTail(temp->data);
                temp = temp->link;
            }
        }

        // 指定運算子
        Chain<T>& operator=(const Chain<T>& other){
            if(this == &other){
                return *this;
            }

            clear();

            ChainNode<T>* temp = other.head->link;

            while(temp != other.head){
                insertTail(temp->data);
                temp = temp->link;
            }

            return *this;
        }

        // 解構子
        ~Chain(){
            clear();
            returnNode(head);
        }

        // 判斷是否為空
        bool isEmpty() const{
            if(head->link == head){
                return true;
            }

            return false;
        }

        // 計算節點數量
        int size() const{
            int count = 0;

            ChainNode<T>* temp = head->link;

            while(temp != head){
                count = count + 1;
                temp = temp->link;
            }

            return count;
        }

        // 新增至頭部
        void insertHead(const T& data){
            ChainNode<T>* newNode = getNode();

            newNode->data = data;
            newNode->link = head->link;

            head->link = newNode;
        }

        // 新增至尾部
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

        // 新增至指定位置
        void insertPos(int pos, const T& data){
            int count = size();

            if(pos < 0 || pos > count){
                return;
            }

            if(pos == 0){
                insertHead(data);
                return;
            }

            if(pos == count){
                insertTail(data);
                return;
            }

            ChainNode<T>* temp = head->link;

            for(int i = 0; i < pos - 1; i = i + 1){
                temp = temp->link;
            }

            ChainNode<T>* newNode = getNode();

            newNode->data = data;
            newNode->link = temp->link;
            temp->link = newNode;
        }

        // 刪除頭部
        void deleteHead(){
            if(isEmpty()){
                return;
            }

            ChainNode<T>* temp = head->link;

            head->link = temp->link;

            returnNode(temp);
        }

        // 刪除尾部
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

        // 刪除指定位置
        void deletePos(int pos){
            int count = size();

            if(pos < 0 || pos >= count){
                return;
            }

            if(pos == 0){
                deleteHead();
                return;
            }

            if(pos == count - 1){
                deleteTail();
                return;
            }

            ChainNode<T>* temp = head->link;

            for(int i = 0; i < pos - 1; i = i + 1){
                temp = temp->link;
            }

            ChainNode<T>* current = temp->link;

            temp->link = current->link;

            returnNode(current);
        }

        // 清空所有資料節點
        void clear(){
            while(head->link != head){
                deleteHead();
            }
        }

        // Iterator 起點
        iterator Begin() const{
            return iterator(head->link);
        }

        // Iterator 終點
        iterator End() const{
            return iterator(head);
        }

        // 釋放 Available List 的記憶體
        static void releaseAvailable(){
            while(available != nullptr){
                ChainNode<T>* temp = available;

                available = available->link;

                delete temp;
            }
        }
};

template<class T>
ChainNode<T>* Chain<T>::available = nullptr;

// ========================================
// 4. Term
// ========================================

template<class T>
struct Term{
    T coef;
    int exp;
};

// ========================================
// 5. Polynomial
// ========================================

template<class T>
class Polynomial{
    private:
        Chain<Term<T>> poly;

    public:
        // 建構子
        Polynomial(){
        }

        // 複製建構子
        Polynomial(const Polynomial<T>& a){
            poly = a.poly;
        }

        // 指定運算子
        const Polynomial<T>& operator=(const Polynomial<T>& a){
            if(this == &a){
                return *this;
            }

            poly = a.poly;

            return *this;
        }

        // 解構子
        ~Polynomial(){
            poly.clear();
        }

        // 新增多項式的一個項目
        void newTerm(T coef, int exp){
            if(coef == 0){
                return;
            }

            int pos = 0;

            typename Chain<Term<T>>::iterator temp = poly.Begin();
            typename Chain<Term<T>>::iterator end = poly.End();

            while(temp != end){

                // 如果找到相同的指數
                if((*temp).exp == exp){
                    (*temp).coef = (*temp).coef + coef;

                    if((*temp).coef == 0){
                        poly.deletePos(pos);
                    }

                    return;
                }

                // 按照指數由大到小排列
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

        // 輸入運算子 >>
        friend istream& operator>>(istream& is, Polynomial<T>& a){
            int n;
            T coef;
            int exp;

            is >> n;

            if(!is || n < 0){
                is.setstate(ios::failbit);
                return is;
            }

            a.poly.clear();

            for(int i = 0; i < n; i = i + 1){
                if(!(is >> coef >> exp)){
                    return is;
                }

                a.newTerm(coef, exp);
            }

            return is;
        }

        // 輸出運算子 <<
        friend ostream& operator<<(ostream& os, const Polynomial<T>& a){
            os << a.poly.size();

            typename Chain<Term<T>>::iterator temp = a.poly.Begin();
            typename Chain<Term<T>>::iterator end = a.poly.End();

            while(temp != end){
                os << " " << (*temp).coef;
                os << " " << (*temp).exp;

                ++temp;
            }

            return os;
        }

        // 多項式加法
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

        // 多項式減法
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

        // 多項式乘法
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

        // 多項式代入求值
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
};

// ========================================
// 6. Main
// ========================================

int main(){

    {
        Polynomial<int> A;
        Polynomial<int> B;
        Polynomial<int> C;

        cout << "Input Polynomial A: ";
        cin >> A;

        cout << "Input Polynomial B: ";
        cin >> B;

        if(!cin){
            cout << "Invalid input" << endl;
        }
        else{
            cout << "A = " << A << endl;
            cout << "B = " << B << endl;

            C = A + B;
            cout << "A + B = " << C << endl;

            C = A - B;
            cout << "A - B = " << C << endl;

            C = A * B;
            cout << "A * B = " << C << endl;

            float x;

            cout << "Input x: ";

            if(cin >> x){
                cout << "A(x) = " << A.Evaluate(x) << endl;
                cout << "B(x) = " << B.Evaluate(x) << endl;
            }

            // 測試複製建構子
            Polynomial<int> D(A);

            cout << "Copy A = " << D << endl;

            // 測試指定運算子
            D = B;

            cout << "D = B: " << D << endl;
        }
    }

    // 所有 Polynomial 解構後才釋放 Available List
    Chain<Term<int>>::releaseAvailable();

    return 0;
}
