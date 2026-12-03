#ifndef LINKEDLIST_H
#define LINKEDLIST_H

#include <stddef.h>

/**
 * @struct Node
 * @brief Nó da lista ligada.
 */
typedef struct Node {
    void*        data; /**< Ponteiro para o dado guardado (pertence a quem o inseriu). */
    struct Node* next; /**< Próximo nó, ou NULL se for o último. */

} Node;

/**
 * @struct LinkedList
 * @brief Lista simplesmente ligada com ponteiros para o primeiro e o último nó.
 *
 * A lista guarda apenas os ponteiros recebidos, não copia os dados.
 * Não alterar os campos diretamente, usar as funções abaixo.
 */
typedef struct LinkedList {
    Node*  start;       /**< Primeiro nó (NULL se vazia). */
    Node*  end;       /**< Último nó (NULL se vazia). */
    size_t itemsCount; /**< Número de elementos na lista. */
    size_t dataSize;
} LinkedList;

/**
 * @brief Inicializa uma lista vazia.
 * @param list Lista a inicializar (não pode ser NULL).
 */
void initLinkedList(LinkedList* list,size_t dataSize);


/**
 * @brief Insere um elemento no fim da lista, inicializa memoria com malloc pelo que se deve garantir a limpeza de memoria com pop ou destroy
 * Realiza uma copia da memoria dada em data pelo que não é muito recomendado para estruturas complexas.

 * @return 1 em caso de sucesso; 0 se a alocação do nó falhar (lista inalterada).
 */
int pushAtEndLinkedList(LinkedList* list, void* data);


/**
 * @brief Obtém o dado do primeiro elemento sem o remover. O(1).
 */
void popAtStartLinkedList(LinkedList* list);
/**
 * @brief
* Liberta toda a memoria associada aos elementos da lista
 */
void destroyLinkedList(LinkedList* list);


#endif