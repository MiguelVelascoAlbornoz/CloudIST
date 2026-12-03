#include "LinkedList.h"

#include <stdlib.h>
#include <string.h>

void initLinkedList(LinkedList* list,size_t dataSize) {
    list->start = NULL;
    list->end = NULL;
    list->itemsCount = 0;
    list->dataSize = dataSize;
}

void destroyLinkedList(LinkedList* list) {
    Node* node = list->start;
    while (node) {
        Node* next = node->next;
        free(node->data);
        free(node);

        node = next;
    }
    initLinkedList(list,0);
}

int pushAtEndLinkedList(LinkedList* list,void* data) {
    Node* node = malloc(sizeof(Node));
    if (!node) return 0;
    node->data = malloc(list->dataSize);
    if (!node->data)
    {
        free(node);
        return 0;
    }
    memcpy(node->data, data, list->dataSize);
    node->next = NULL;
    if (list->end) list->end->next = node; //Meter no ultimo elemento este como ultimo
    else          list->start = node; //Se não havia ultimo elemento passa a ser este
    list->end = node;
    list->itemsCount++;
    return 1;
    return 1;
}

void popAtStartLinkedList(LinkedList* list) {
    if (!list->start) return;
    Node* popNode = list->start;
    list->start = popNode->next;
    if (!list->start) list->end = NULL;   // ficou vazia
    free(popNode->data);
    free(popNode);
    list->itemsCount--;
}


