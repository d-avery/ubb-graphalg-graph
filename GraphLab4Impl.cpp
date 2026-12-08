/* 
Gadalean David, gdim2533, 521/1, GraphLab4Impl.cpp
Graph class implementation, Lab 4: trees
*/
#include "Graph.h"

bool Graph::isTree() const {
    if (!mIsTree.has_value()) {
        mIsTree = isConnected() && !hasCycle() && mEdgesMaster.size() == mNodesMaster.size() - 1;
    }
    return mIsTree.value();
}

std::vector<std::size_t> Graph::getParentArray() const {
    if (!mHasParentArray) {

    }
}

