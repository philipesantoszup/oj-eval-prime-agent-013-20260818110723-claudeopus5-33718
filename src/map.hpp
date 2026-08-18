/**
 * implement a container like std::map
 */
#ifndef SJTU_MAP_HPP
#define SJTU_MAP_HPP

// only for std::less<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

template<
    class Key,
    class T,
    class Compare = std::less<Key>
> class map {
   public:
    typedef pair<const Key, T> value_type;

   private:
    struct Node {
        value_type data;
        Node *left, *right, *parent;
        int height;
        Node(const value_type &v, Node *p)
            : data(v), left(nullptr), right(nullptr), parent(p), height(1) {}
        Node(const Key &k, const T &v, Node *p)
            : data(k, v), left(nullptr), right(nullptr), parent(p), height(1) {}
    };

    Node *root;
    Node *leftmost, *rightmost;   // cached min / max for O(1) begin() and --end()
    size_t siz;
    Compare cmp;

    static int h(Node *n) { return n ? n->height : 0; }
    static void upd(Node *n) {
        int a = h(n->left), b = h(n->right);
        n->height = (a > b ? a : b) + 1;
    }

    Node *rotateRight(Node *y) {
        Node *x = y->left;
        y->left = x->right;
        if (x->right) x->right->parent = y;
        x->parent = y->parent;
        if (y->parent) {
            if (y->parent->left == y) y->parent->left = x;
            else y->parent->right = x;
        } else root = x;
        x->right = y;
        y->parent = x;
        upd(y);
        upd(x);
        return x;
    }

    Node *rotateLeft(Node *y) {
        Node *x = y->right;
        y->right = x->left;
        if (x->left) x->left->parent = y;
        x->parent = y->parent;
        if (y->parent) {
            if (y->parent->left == y) y->parent->left = x;
            else y->parent->right = x;
        } else root = x;
        x->left = y;
        y->parent = x;
        upd(y);
        upd(x);
        return x;
    }

    void fixUp(Node *n) {
        while (n) {
            upd(n);
            int bf = h(n->left) - h(n->right);
            if (bf > 1) {
                if (h(n->left->left) >= h(n->left->right)) n = rotateRight(n);
                else { rotateLeft(n->left); n = rotateRight(n); }
            } else if (bf < -1) {
                if (h(n->right->right) >= h(n->right->left)) n = rotateLeft(n);
                else { rotateRight(n->right); n = rotateLeft(n); }
            }
            n = n->parent;
        }
    }

    // swap positions of two nodes in the tree (b may be a descendant of a)
    void swapNode(Node *a, Node *b) {
        if (a == b) return;
        if (a->parent == b) { swapNode(b, a); return; }
        Node *ap = a->parent, *al = a->left, *ar = a->right;
        Node *bp = b->parent, *bl = b->left, *br = b->right;
        int t = a->height; a->height = b->height; b->height = t;

        b->parent = ap;
        if (ap) {
            if (ap->left == a) ap->left = b; else ap->right = b;
        } else root = b;

        if (bp == a) {
            if (al == b) {
                b->left = a;
                b->right = ar;
                if (ar) ar->parent = b;
            } else {
                b->right = a;
                b->left = al;
                if (al) al->parent = b;
            }
            a->parent = b;
        } else {
            b->left = al;
            if (al) al->parent = b;
            b->right = ar;
            if (ar) ar->parent = b;
            a->parent = bp;
            if (bp) {
                if (bp->left == b) bp->left = a; else bp->right = a;
            }
        }
        a->left = bl;
        if (bl) bl->parent = a;
        a->right = br;
        if (br) br->parent = a;
    }

    void eraseNode(Node *z) {
        if (z == leftmost) leftmost = nextNode(z);
        if (z == rightmost) rightmost = prevNode(z);
        if (z->left && z->right) {
            Node *y = z->right;
            while (y->left) y = y->left;
            swapNode(z, y);
        }
        Node *child = z->left ? z->left : z->right;
        Node *p = z->parent;
        if (child) child->parent = p;
        if (!p) root = child;
        else if (p->left == z) p->left = child;
        else p->right = child;
        delete z;
        --siz;
        fixUp(p);
    }

    void destroy(Node *n) {
        while (n) {
            destroy(n->left);
            Node *r = n->right;
            delete n;
            n = r;
        }
    }

    Node *cloneTree(Node *n, Node *p) {
        if (!n) return nullptr;
        Node *cur = new Node(n->data, p);
        cur->height = n->height;
        try {
            cur->left = cloneTree(n->left, cur);
            cur->right = cloneTree(n->right, cur);
        } catch (...) {
            destroy(cur->left);
            destroy(cur->right);
            delete cur;
            throw;
        }
        return cur;
    }

    Node *findNode(const Key &key) const {
        Node *cur = root;
        while (cur) {
            if (cmp(key, cur->data.first)) cur = cur->left;
            else if (cmp(cur->data.first, key)) cur = cur->right;
            else return cur;
        }
        return nullptr;
    }

    Node *minNode() const { return leftmost; }

    Node *maxNode() const { return rightmost; }

    void refreshCache() {
        leftmost = rightmost = nullptr;
        if (!root) return;
        Node *cur = root;
        while (cur->left) cur = cur->left;
        leftmost = cur;
        cur = root;
        while (cur->right) cur = cur->right;
        rightmost = cur;
    }

    static Node *nextNode(Node *n) {
        if (n->right) {
            n = n->right;
            while (n->left) n = n->left;
            return n;
        }
        while (n->parent && n->parent->right == n) n = n->parent;
        return n->parent;  // may be nullptr => end
    }

    static Node *prevNode(Node *n) {
        if (n->left) {
            n = n->left;
            while (n->right) n = n->right;
            return n;
        }
        while (n->parent && n->parent->left == n) n = n->parent;
        return n->parent;  // may be nullptr => before begin
    }

    // insert helper: returns node and whether inserted
    pair<Node *, bool> insertNode(const value_type &value) {
        if (!root) {
            root = new Node(value, nullptr);
            leftmost = rightmost = root;
            siz = 1;
            return pair<Node *, bool>(root, true);
        }
        Node *cur = root;
        while (true) {
            if (cmp(value.first, cur->data.first)) {
                if (cur->left) cur = cur->left;
                else {
                    Node *nn = new Node(value, cur);
                    cur->left = nn;
                    if (cur == leftmost) leftmost = nn;
                    ++siz;
                    fixUp(cur);
                    return pair<Node *, bool>(nn, true);
                }
            } else if (cmp(cur->data.first, value.first)) {
                if (cur->right) cur = cur->right;
                else {
                    Node *nn = new Node(value, cur);
                    cur->right = nn;
                    if (cur == rightmost) rightmost = nn;
                    ++siz;
                    fixUp(cur);
                    return pair<Node *, bool>(nn, true);
                }
            } else {
                return pair<Node *, bool>(cur, false);
            }
        }
    }

    Node *insertDefault(const Key &key) {
        if (!root) {
            root = new Node(key, T(), nullptr);
            leftmost = rightmost = root;
            siz = 1;
            return root;
        }
        Node *cur = root;
        while (true) {
            if (cmp(key, cur->data.first)) {
                if (cur->left) cur = cur->left;
                else {
                    Node *nn = new Node(key, T(), cur);
                    cur->left = nn;
                    if (cur == leftmost) leftmost = nn;
                    ++siz;
                    fixUp(cur);
                    return nn;
                }
            } else if (cmp(cur->data.first, key)) {
                if (cur->right) cur = cur->right;
                else {
                    Node *nn = new Node(key, T(), cur);
                    cur->right = nn;
                    if (cur == rightmost) rightmost = nn;
                    ++siz;
                    fixUp(cur);
                    return nn;
                }
            } else return cur;
        }
    }

   public:
    class const_iterator;

    class iterator {
        friend class map;
        friend class const_iterator;

       private:
        map *mp;
        Node *nd;   // nullptr means end()

       public:
        typedef pair<const Key, T> value_type;
        typedef ptrdiff_t difference_type;
        typedef value_type *pointer;
        typedef value_type &reference;

        iterator() : mp(nullptr), nd(nullptr) {}
        iterator(map *m, Node *n) : mp(m), nd(n) {}
        iterator(const iterator &other) : mp(other.mp), nd(other.nd) {}

        iterator operator++(int) {
            iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        iterator &operator++() {
            if (!mp || !nd) throw invalid_iterator();
            nd = map::nextNode(nd);
            return *this;
        }

        iterator operator--(int) {
            iterator tmp = *this;
            --(*this);
            return tmp;
        }

        iterator &operator--() {
            if (!mp) throw invalid_iterator();
            if (!nd) {
                Node *m = mp->maxNode();
                if (!m) throw invalid_iterator();
                nd = m;
                return *this;
            }
            Node *p = map::prevNode(nd);
            if (!p) throw invalid_iterator();
            nd = p;
            return *this;
        }

        value_type &operator*() const {
            if (!nd) throw invalid_iterator();
            return nd->data;
        }

        value_type *operator->() const noexcept {
            return &(nd->data);
        }

        bool operator==(const iterator &rhs) const {
            return mp == rhs.mp && nd == rhs.nd;
        }

        bool operator==(const const_iterator &rhs) const {
            return mp == rhs.mp && nd == rhs.nd;
        }

        bool operator!=(const iterator &rhs) const {
            return !(*this == rhs);
        }

        bool operator!=(const const_iterator &rhs) const {
            return !(*this == rhs);
        }
    };

    class const_iterator {
        friend class map;
        friend class iterator;

       private:
        const map *mp;
        Node *nd;

       public:
        typedef pair<const Key, T> value_type;
        typedef ptrdiff_t difference_type;
        typedef const value_type *pointer;
        typedef const value_type &reference;

        const_iterator() : mp(nullptr), nd(nullptr) {}
        const_iterator(const map *m, Node *n) : mp(m), nd(n) {}
        const_iterator(const const_iterator &other) : mp(other.mp), nd(other.nd) {}
        const_iterator(const iterator &other) : mp(other.mp), nd(other.nd) {}

        const_iterator operator++(int) {
            const_iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        const_iterator &operator++() {
            if (!mp || !nd) throw invalid_iterator();
            nd = map::nextNode(nd);
            return *this;
        }

        const_iterator operator--(int) {
            const_iterator tmp = *this;
            --(*this);
            return tmp;
        }

        const_iterator &operator--() {
            if (!mp) throw invalid_iterator();
            if (!nd) {
                Node *m = mp->maxNode();
                if (!m) throw invalid_iterator();
                nd = m;
                return *this;
            }
            Node *p = map::prevNode(nd);
            if (!p) throw invalid_iterator();
            nd = p;
            return *this;
        }

        const value_type &operator*() const {
            if (!nd) throw invalid_iterator();
            return nd->data;
        }

        const value_type *operator->() const noexcept {
            return &(nd->data);
        }

        bool operator==(const const_iterator &rhs) const {
            return mp == rhs.mp && nd == rhs.nd;
        }

        bool operator==(const iterator &rhs) const {
            return mp == rhs.mp && nd == rhs.nd;
        }

        bool operator!=(const const_iterator &rhs) const {
            return !(*this == rhs);
        }

        bool operator!=(const iterator &rhs) const {
            return !(*this == rhs);
        }
    };

    map() : root(nullptr), leftmost(nullptr), rightmost(nullptr), siz(0), cmp() {}

    map(const map &other)
        : root(nullptr), leftmost(nullptr), rightmost(nullptr), siz(0), cmp(other.cmp) {
        root = cloneTree(other.root, nullptr);
        siz = other.siz;
        refreshCache();
    }

    map &operator=(const map &other) {
        if (this == &other) return *this;
        Node *newRoot = cloneTree(other.root, nullptr);
        destroy(root);
        root = newRoot;
        siz = other.siz;
        cmp = other.cmp;
        refreshCache();
        return *this;
    }

    ~map() {
        destroy(root);
        root = nullptr;
        leftmost = rightmost = nullptr;
        siz = 0;
    }

    T &at(const Key &key) {
        Node *n = findNode(key);
        if (!n) throw index_out_of_bound();
        return n->data.second;
    }

    const T &at(const Key &key) const {
        Node *n = findNode(key);
        if (!n) throw index_out_of_bound();
        return n->data.second;
    }

    T &operator[](const Key &key) {
        return insertDefault(key)->data.second;
    }

    const T &operator[](const Key &key) const {
        Node *n = findNode(key);
        if (!n) throw index_out_of_bound();
        return n->data.second;
    }

    iterator begin() { return iterator(this, minNode()); }

    const_iterator cbegin() const { return const_iterator(this, minNode()); }

    iterator end() { return iterator(this, nullptr); }

    const_iterator cend() const { return const_iterator(this, nullptr); }

    bool empty() const { return siz == 0; }

    size_t size() const { return siz; }

    void clear() {
        destroy(root);
        root = nullptr;
        leftmost = rightmost = nullptr;
        siz = 0;
    }

    pair<iterator, bool> insert(const value_type &value) {
        pair<Node *, bool> res = insertNode(value);
        return pair<iterator, bool>(iterator(this, res.first), res.second);
    }

    void erase(iterator pos) {
        if (pos.mp != this || pos.nd == nullptr) throw invalid_iterator();
        eraseNode(pos.nd);
    }

    size_t count(const Key &key) const {
        return findNode(key) ? 1 : 0;
    }

    iterator find(const Key &key) {
        return iterator(this, findNode(key));
    }

    const_iterator find(const Key &key) const {
        return const_iterator(this, findNode(key));
    }
};

}

#endif
