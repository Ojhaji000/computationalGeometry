#include "CDLL.h"
GeomLearning::CDLL::CDLL(){}
GeomLearning::CDLL::~CDLL(){
    while (size > 0) {
        DeleteNodeAt(0);
    }    
}
void GeomLearning::CDLL::Validate() const {
    if(size == 0){
        assert(head == nullptr && tail == nullptr);
        return;
    }else{
        assert(head != nullptr && tail != nullptr);
        assert(head->prev == tail);
        assert(tail->next == head);
    }
}
void GeomLearning::CDLL::InsertNewNodeAt(Point2d newPoint, int index){
    if(index < 0 || index > size){
        std::cout<<"Index out of range"<<std::endl;
        return;
    }

    Node* newNode = new Node {newPoint, nullptr, nullptr};

    
    if (size == 0){
        // case 1: empty list
        head = tail = newNode;
        newNode->prev = newNode;
        newNode->next = newNode;
    }else if(index == 0){
        // case 2: new node at head/index 0
        newNode->next = head;
        newNode->prev = tail;
        head->prev = newNode;
        tail->next = newNode;
        head = newNode;
    }else if(index == size){
        // case 3: new node at tail
        newNode->prev = tail;
        newNode->next = head;
        tail->next = newNode;
        head->prev = newNode;
        tail = newNode;        
    }else{
        // case 4: insert at middle
        Node *curr = head;
        for(int i = 0; i < index; i++){
            curr = curr->next;
        }
        newNode->prev = curr->prev;
        newNode->next = curr;
        curr->prev->next = newNode;
        curr->prev = newNode;
    }
    size++;
    Validate();
}
void GeomLearning::CDLL::DeleteNodeAt(int index){
    if(index < 0 || index >= size){
        std::cout<<"Index out of range"<<std::endl;
        return;
    }

    Node *target = head;
    if(size == 1){
        head = tail = nullptr;
    }else{
        for(int i = 0; i< index; i++){
            target = target->next;
        }
        target->prev->next = target->next;
        target->next->prev = target->prev;
        if (target == head) {
            head = target->next;
        }else if (target == tail) {
            tail = target->prev;
        }
    }
    delete target;
    size--;
    Validate();
}
