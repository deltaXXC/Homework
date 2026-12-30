#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <stdexcept>
#include <utility>
using namespace std;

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

class Matrix {
private:
    struct Pool {
        Node* freeHead = nullptr;

        Node* acquire() {
            if (freeHead == nullptr) {
                return new Node();
            }
            Node* p = freeHead;
            freeHead = p->rowLink;
            *p = Node();
            return p;
        }

        void release(Node* p) {
            p->rowLink = freeHead;
            p->colLink = nullptr;
            freeHead = p;
        }

        ~Pool() {
            while (freeHead != nullptr) {
                Node* p = freeHead;
                freeHead = p->rowLink;
                delete p;
            }
        }
    };

    static Pool& pool() {
        static Pool p;
        return p;
    }

    Node* head;
    Node* dimensions;
    Node* rowTail;
    int terms;

    int rows() const {
        return dimensions->row;
    }

    int cols() const {
        return dimensions->col;
    }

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

    void rebuildColumns() {
        vector<Node*> first(cols(), nullptr);
        vector<Node*> last(cols(), nullptr);

        for (Node* p = head->rowLink; p != head; p = p->rowLink) {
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

    void swapState(Matrix& other) {
        swap(head, other.head);
        swap(dimensions, other.dimensions);
        swap(rowTail, other.rowTail);
        swap(terms, other.terms);
    }

    static bool before(Node* a, Node* b) {
        if (a->row < b->row) {
            return true;
        }
        if (a->row == b->row && a->col < b->col) {
            return true;
        }
        return false;
    }

    Matrix combine(const Matrix& b, int sign) const {
        if (rows() != b.rows() || cols() != b.cols()) {
            throw invalid_argument("Matrix dimensions do not match!");
        }

        Matrix result(rows(), cols());
        Node* p = head->rowLink;
        Node* q = b.head->rowLink;

        while (p != head || q != b.head) {
            if (q == b.head || (p != head && before(p, q))) {
                result.append(p->row, p->col, p->value);
                p = p->rowLink;
            }
            else if (p == head || before(q, p)) {
                result.append(q->row, q->col, sign * q->value);
                q = q->rowLink;
            }
            else {
                result.append(p->row, p->col, p->value + sign * q->value);
                p = p->rowLink;
                q = q->rowLink;
            }
        }
        result.rebuildColumns();
        return result;
    }

public:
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

    Matrix(const Matrix& a): Matrix(a.rows(), a.cols()) {
        Node* p = a.head->rowLink;
        while (p != a.head) {
            append(p->row, p->col, p->value);
            p = p->rowLink;
        }
        rebuildColumns();
    }

    const Matrix& operator=(const Matrix& a) {
        if (this != &a) {
            Matrix temp(a);
            swapState(temp);
        }
        return *this;
    }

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
            if (line.find_first_not_of(" \t\r") == string::npos) {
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

            if (i < 0 || i >= r || j < 0 || j >= c ||
                i < prevR || (i == prevR && j <= prevC)) {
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

    friend ostream& operator<<(ostream& os, const Matrix& m) {
        os << "Dimensions: " << m.rows() << " x " << m.cols() << endl;
        os << "Nonzero terms: " << m.terms << endl;
        os << "Row Col Value" << endl;

        Node* p = m.head->rowLink;
        while (p != m.head) {
            os << p->row << " " << p->col << " " << p->value << endl;
            p = p->rowLink;
        }
        return os;
    }

    Matrix operator+(const Matrix& b) const {
        return combine(b, 1);
    }

    Matrix operator-(const Matrix& b) const {
        return combine(b, -1);
    }

    Matrix operator*(const Matrix& b) const {
        if (cols() != b.rows()) {
            throw invalid_argument("Cannot multiply these matrices!");
        }

        Matrix result(rows(), b.cols());
        Node* aStart = head->rowLink;

        while (aStart != head) {
            int i = aStart->row;
            Node* aEnd = aStart;

            while (aEnd != head && aEnd->row == i) {
                aEnd = aEnd->rowLink;
            }

            Node* bStart = b.head->colLink;
            while (bStart != b.head) {
                int j = bStart->col;
                Node* bEnd = bStart;

                while (bEnd != b.head && bEnd->col == j) {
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

    Matrix Transpose() const {
        Matrix result(cols(), rows());
        Node* p = head->colLink;

        while (p != head) {
            result.append(p->col, p->row, p->value);
            p = p->colLink;
        }
        result.rebuildColumns();
        return result;
    }
};

int main() {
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

        if (!(cin >> choice)) {
            break;
        }

        try {
            switch (choice) {
            case 1:
            case 2: {
                Matrix& target = (choice == 1) ? A : B;
                cout << "Input Matrix " << (choice == 1 ? "A" : "B") << ":" << endl;
                cout << "First line: rows cols" << endl;
                cout << "Next lines: row col value" << endl;
                cout << "End with -1 -1 0" << endl;

                if (cin >> target) {
                    cout << "Matrix created!" << endl;
                }
                else {
                    cout << "Invalid input!" << endl;
                    if (cin.eof() || cin.bad()) {
                        return 0;
                    }
                    cin.clear();
                }
                break;
            }
            case 3: {
                cout << "\nMatrix A:" << endl;
                cout << A;
                cout << "\nMatrix B:" << endl;
                cout << B;
                break;
            }
            case 4: {
                Matrix C = A + B;
                cout << "A + B:" << endl;
                cout << C;
                break;
            }
            case 5: {
                Matrix C = A - B;
                cout << "A - B:" << endl;
                cout << C;
                break;
            }
            case 6: {
                Matrix C = A * B;
                cout << "A * B:" << endl;
                cout << C;
                break;
            }
            case 7: {
                Matrix C = A.Transpose();
                cout << "Transpose of A:" << endl;
                cout << C;
                break;
            }
            case 8: {
                Matrix C = B.Transpose();
                cout << "Transpose of B:" << endl;
                cout << C;
                break;
            }
            case 9: {
                Matrix C(A);
                cout << "Copy of A:" << endl;
                cout << C;
                break;
            }
            case 10: {
                Matrix C;
                C = A;
                cout << "Assigned Matrix:" << endl;
                cout << C;
                break;
            }
            case 0:
                cout << "Program closed!" << endl;
                return 0;

            default:
                cout << "Invalid choice!" << endl;
                break;
            }
        }
        catch (const invalid_argument& e) {
            cerr << "Error: " << e.what() << endl;
        }
    }
    return 0;
}
