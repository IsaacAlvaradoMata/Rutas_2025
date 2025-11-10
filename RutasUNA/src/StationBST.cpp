#include "StationBST.hpp"

#include <utility>

bool StationBST::insert(const Station& station) {
    return insert(root, station);
}

bool StationBST::remove(int id) {
    if (remove(root, id)) {
        --nodeCount;
        return true;
    }
    return false;
}

Station* StationBST::find(int id) {
    Node* node = findNode(root.get(), id);
    return node ? &node->data : nullptr;
}

const Station* StationBST::find(int id) const {
    Node* node = findNode(root.get(), id);
    return node ? &node->data : nullptr;
}

std::vector<Station> StationBST::traverseInOrder() const {
    std::vector<Station> result;
    traverseInOrder(root, result);
    return result;
}

std::vector<Station> StationBST::traversePreOrder() const {
    std::vector<Station> result;
    traversePreOrder(root, result);
    return result;
}

std::vector<Station> StationBST::traversePostOrder() const {
    std::vector<Station> result;
    traversePostOrder(root, result);
    return result;
}

std::vector<Station> StationBST::findByRoute(const std::string& routeName) const {
    std::vector<Station> result;
    collectRouteMatches(root, routeName, result);
    return result;
}

bool StationBST::empty() const {
    return nodeCount == 0;
}

size_t StationBST::size() const {
    return nodeCount;
}

bool StationBST::insert(std::unique_ptr<Node>& current, const Station& station) {
    if (!current) {
        current = std::make_unique<Node>(station);
        ++nodeCount;
        return true;
    }
    if (station.id < current->data.id) {
        return insert(current->left, station);
    }
    if (station.id > current->data.id) {
        return insert(current->right, station);
    }
    current->data = station;
    return false;
}

bool StationBST::remove(std::unique_ptr<Node>& current, int id) {
    if (!current) {
        return false;
    }
    if (id < current->data.id) {
        return remove(current->left, id);
    }
    if (id > current->data.id) {
        return remove(current->right, id);
    }
    if (!current->left && !current->right) {
        current.reset();
    } else if (!current->left) {
        current = std::move(current->right);
    } else if (!current->right) {
        current = std::move(current->left);
    } else {
        std::unique_ptr<Node>& successor = findMin(current->right);
        current->data = successor->data;
        remove(current->right, successor->data.id);
    }
    return true;
}

StationBST::Node* StationBST::findNode(Node* current, int id) const {
    if (!current) {
        return nullptr;
    }
    if (id < current->data.id) {
        return findNode(current->left.get(), id);
    }
    if (id > current->data.id) {
        return findNode(current->right.get(), id);
    }
    return current;
}

void StationBST::traverseInOrder(const std::unique_ptr<Node>& current, std::vector<Station>& result) const {
    if (!current) {
        return;
    }
    traverseInOrder(current->left, result);
    result.push_back(current->data);
    traverseInOrder(current->right, result);
}

void StationBST::traversePreOrder(const std::unique_ptr<Node>& current, std::vector<Station>& result) const {
    if (!current) {
        return;
    }
    result.push_back(current->data);
    traversePreOrder(current->left, result);
    traversePreOrder(current->right, result);
}

void StationBST::traversePostOrder(const std::unique_ptr<Node>& current, std::vector<Station>& result) const {
    if (!current) {
        return;
    }
    traversePostOrder(current->left, result);
    traversePostOrder(current->right, result);
    result.push_back(current->data);
}

void StationBST::collectRouteMatches(const std::unique_ptr<Node>& current, const std::string& routeName, std::vector<Station>& result) const {
    if (!current) {
        return;
    }
    collectRouteMatches(current->left, routeName, result);
    if (current->data.route == routeName) {
        result.push_back(current->data);
    }
    collectRouteMatches(current->right, routeName, result);
}

std::unique_ptr<StationBST::Node>& StationBST::findMin(std::unique_ptr<Node>& current) {
    std::unique_ptr<Node>* ptr = &current;
    while ((*ptr)->left) {
        ptr = &(*ptr)->left;
    }
    return *ptr;
}
