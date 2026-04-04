#pragma once
#include "Point2d.h"
namespace GeomLearning{
    struct Node{
        Point2d point;
        Node *prev;
        Node *next;
    };
}