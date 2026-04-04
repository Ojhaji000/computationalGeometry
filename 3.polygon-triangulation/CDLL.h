#pragma once
#include <cstdlib>
#include <iostream>
#include <cassert>
#include "Node.h"
namespace GeomLearning{
    class CDLL{
    public:
        Node *head = nullptr;
        Node *tail = nullptr;
        int size = 0;

        CDLL() = default;
        ~CDLL();    
        void Validate() const;
        void InsertNewNodeAt(Point2d point, int index);
        void DeleteNodeAt(int index);
    };    
}