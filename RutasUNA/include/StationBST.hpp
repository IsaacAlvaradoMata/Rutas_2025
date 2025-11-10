#pragma once

#include "Station.hpp"

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class StationBST {
public:
    bool insert(const Station& station);
    bool remove(int id);
    Station* find(int id);
    const Station* find(int id) const;
    std::vector<Station> traverseInOrder() const;
    std::vector<Station> traversePreOrder() const;
    std::vector<Station> traversePostOrder() const;
    std::vector<Station> findByRoute(const std::string& routeName) const;
    bool empty() const;
    size_t size() const;

private:
    struct Node {
        Station data;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;

        explicit Node(Station value) : data(std::move(value)) {}
    };

    std::unique_ptr<Node> root;
    size_t nodeCount{};

    bool insert(std::unique_ptr<Node>& current, const Station& station);
    bool remove(std::unique_ptr<Node>& current, int id);
    Node* findNode(Node* current, int id) const;
    void traverseInOrder(const std::unique_ptr<Node>& current, std::vector<Station>& result) const;
    void traversePreOrder(const std::unique_ptr<Node>& current, std::vector<Station>& result) const;
    void traversePostOrder(const std::unique_ptr<Node>& current, std::vector<Station>& result) const;
    void collectRouteMatches(const std::unique_ptr<Node>& current, const std::string& routeName, std::vector<Station>& result) const;
    std::unique_ptr<Node>& findMin(std::unique_ptr<Node>& current);
};
