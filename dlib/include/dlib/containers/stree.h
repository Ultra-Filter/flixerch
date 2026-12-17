#pragma once

#include <dlib/memory/carena.h>

typedef struct SearchTreeNode {
    struct SearchTreeNode* first;
    struct SearchTreeNode* left;
} SearchTreeNode;

typedef struct SearchTree {
    ChunkArena arena;
    SearchTreeNode * root;
} SearchTree;
