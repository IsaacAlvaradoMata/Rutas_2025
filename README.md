# RutasUNA — Public Transport Route Management System

**Tech stack:** C++17, Qt (Widgets), custom weighted graph (adjacency list), binary search tree (BST), file-based persistence (plain text)

---

**Problem:**
Public transport networks require efficient tools to manage stops, define weighted connections between them, handle route closures, and compute optimal paths — tasks that become increasingly complex as the network grows.

**Solution:**
A desktop application that models the transport network as a weighted undirected graph, enabling operators to add and remove stations, register routes with travel-time weights, toggle closures, and run multiple pathfinding algorithms with real-time visual feedback on an interactive map.

**Architecture:**
The project follows a layered modular architecture: a persistence layer (`DataManager`) handles file I/O for stations, routes, closures, and reports; a domain layer (`RouteGraph`, `StationBST`) encapsulates graph traversal and BST operations; and a presentation layer (`MainWindow`, `MapView`, `SidebarWidget`) built with Qt Widgets renders the map, markers, and edges and wires user interactions to domain logic.

**Impact:**
Supports six graph algorithms — BFS, DFS, Dijkstra, Floyd-Warshall, Kruskal MST, and Prim MST — allowing transport planners to evaluate network connectivity, find shortest paths between any two stops, and compute minimum spanning trees, all visualized directly on the map with highlighted edges.

**Role:**
Sole developer responsible for the full project — system design, implementation of all data structures and graph algorithms from scratch in C++17, Qt-based UI development, and file persistence layer.
