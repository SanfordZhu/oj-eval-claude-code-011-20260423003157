#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include "exceptions.hpp"

namespace sjtu {
/**
 * @brief a container like std::priority_queue which is a heap internal.
 * **Exception Safety**: The `Compare` operation might throw exceptions for certain data.
 * In such cases, any ongoing operation should be terminated, and the priority queue should be restored to its original state before the operation began.
 */
template<typename T, class Compare = std::less<T>>
class priority_queue {
private:
    struct Node {
        T value;
        Node* left;
        Node* right;
        int dist; // null path length for leftist heap

        Node(const T& val) : value(val), left(nullptr), right(nullptr), dist(0) {}
    };

    Node* root;
    size_t queue_size;
    Compare comp;

    // Helper function to swap two nodes
    void swap(Node*& a, Node*& b) {
        Node* temp = a;
        a = b;
        b = temp;
    }

    // Merge two leftist heaps with exception safety
    Node* merge_nodes(Node* a, Node* b) {
        if (a == nullptr) return b;
        if (b == nullptr) return a;

        try {
            // Compare using comp (which is std::less<T> by default)
            // For max-heap, we want larger elements on top
            // If comp(a->value, b->value) is true, then a < b, so b should be root
            if (comp(a->value, b->value)) {
                swap(a, b);
            }
        } catch (...) {
            // If comparator throws, rethrow as runtime_error
            throw sjtu::runtime_error();
        }

        // Recursively merge
        a->right = merge_nodes(a->right, b);

        // Maintain leftist property: left child has larger dist
        if (a->left == nullptr || (a->right != nullptr && a->left->dist < a->right->dist)) {
            swap(a->left, a->right);
        }

        // Update dist
        a->dist = (a->right == nullptr) ? 0 : a->right->dist + 1;

        return a;
    }

    // Deep copy a tree
    Node* copy_tree(Node* node) {
        if (node == nullptr) return nullptr;
        Node* new_node = new Node(node->value);
        new_node->dist = node->dist;
        new_node->left = copy_tree(node->left);
        new_node->right = copy_tree(node->right);
        return new_node;
    }

    // Delete a tree
    void delete_tree(Node* node) {
        if (node == nullptr) return;
        delete_tree(node->left);
        delete_tree(node->right);
        delete node;
    }

public:
	/**
	 * @brief default constructor
	 */
	priority_queue() : root(nullptr), queue_size(0) {}

	/**
	 * @brief copy constructor
	 * @param other the priority_queue to be copied
	 */
	priority_queue(const priority_queue &other) : root(copy_tree(other.root)), queue_size(other.queue_size) {}

	/**
	 * @brief deconstructor
	 */
	~priority_queue() {
        delete_tree(root);
    }

	/**
	 * @brief Assignment operator
	 * @param other the priority_queue to be assigned from
	 * @return a reference to this priority_queue after assignment
	 */
	priority_queue &operator=(const priority_queue &other) {
        if (this == &other) return *this;
        delete_tree(root);
        root = copy_tree(other.root);
        queue_size = other.queue_size;
        return *this;
    }

	/**
	 * @brief get the top element of the priority queue.
	 * @return a reference of the top element.
	 * @throws container_is_empty if empty() returns true
	 */
	const T & top() const {
        if (empty()) {
            throw container_is_empty();
        }
        return root->value;
    }

	/**
	 * @brief push new element to the priority queue.
	 * @param e the element to be pushed
	 */
	void push(const T &e) {
        Node* new_node = nullptr;
        try {
            new_node = new Node(e);
            Node* old_root = root;
            try {
                root = merge_nodes(root, new_node);
                queue_size++;
            } catch (...) {
                // If merge_nodes throws, restore root and clean up new_node
                root = old_root;
                delete new_node;
                throw sjtu::runtime_error();
            }
        } catch (const sjtu::runtime_error&) {
            throw; // Rethrow runtime_error
        } catch (...) {
            // If new fails (unlikely), clean up if allocated
            if (new_node) delete new_node;
            throw;
        }
    }

	/**
	 * @brief delete the top element from the priority queue.
	 * @throws container_is_empty if empty() returns true
	 */
	void pop() {
        if (empty()) {
            throw container_is_empty();
        }

        Node* old_root = root;
        Node* left_child = root->left;
        Node* right_child = root->right;

        try {
            root = merge_nodes(left_child, right_child);
            queue_size--;
            delete old_root;
        } catch (...) {
            // If merge_nodes throws, restore root
            root = old_root;
            throw sjtu::runtime_error();
        }
    }

	/**
	 * @brief return the number of elements in the priority queue.
	 * @return the number of elements.
	 */
	size_t size() const {
        return queue_size;
    }

	/**
	 * @brief check if the container is empty.
	 * @return true if it is empty, false otherwise.
	 */
	bool empty() const {
        return queue_size == 0;
    }

	/**
	 * @brief merge another priority_queue into this one.
	 * The other priority_queue will be cleared after merging.
	 * The complexity is at most O(logn).
	 * @param other the priority_queue to be merged.
	 */
	void merge(priority_queue &other) {
        if (this == &other) return; // Merging with itself does nothing

        Node* this_old_root = root;
        Node* other_old_root = other.root;
        size_t this_old_size = queue_size;
        size_t other_old_size = other.queue_size;

        try {
            root = merge_nodes(root, other.root);
            queue_size += other.queue_size;

            // Clear other queue
            other.root = nullptr;
            other.queue_size = 0;
        } catch (...) {
            // If merge_nodes throws, restore both queues
            root = this_old_root;
            other.root = other_old_root;
            queue_size = this_old_size;
            other.queue_size = other_old_size;
            throw sjtu::runtime_error();
        }
    }
};

}

#endif