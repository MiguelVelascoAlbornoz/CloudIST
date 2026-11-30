#ifndef FILESYSTEM__H
#define FILESYSTEM__H

#include <stddef.h>
#include <sys/types.h>

/**
 * Um ficheiro sera copiado em chunks de esta quantidade de bytes.
 * Isto por que copiar byte por byte de um ficheiro a outro é demasiado lento mas tambem levar todos byte sde um ficheiro á ram ao mesmo tmepo pode ser uma má ideia se o ficheiro for demasiado pesado.
 * Caso a função falhar o ressultado quanto a existencia do ficheiro de destino e se foi copiado cada byte de forma exata é impredecivel
 */
#define FILE_COPY_CHUNK_SIZE 8192

/**
 * Checks whether a path exists and is a directory.
 *
 * @param path Directory path.
 *
 * @return 1 if it exists and is a directory, 0 otherwise.
 */
int path_exists(const char *path);

/**
 * Checks whether a path exists and is a regular file.
 *
 * @param path File path.
 *
 * @return 1 if it exists and is a regular file, 0 otherwise.
 */
int file_exists(const char *path);

/**
 * Converts the given path into an absolute path, resolving symbolic links,
 * relative components ('.' and '..'), and redundant separators. The resolved
 * path is copied into the provided buffer.
 *
 * @param path Path to resolve.
 * @param buffer Destination buffer where the absolute path will be stored.
 * @param size Size of the destination buffer, in bytes.
 *
 * @return 0 if the path was successfully resolved and copied to the buffer
 * @return 1 if the path could not be resolved or the buffer is too small.
 */
int absolute_path(const char *path, char *buffer, size_t size);

//@r

/**
 * @details
 * Tem de se garantir que a diretoria src já exista.
 * Cria a diretoria dst caso não exista.
 * Caso qualquer etapa tenha falhado o diretorio dst nao existira
 * @param src Path aonde se vao copiar os ficheiros, tem de se garantir a sua existencia antes da chamada
 * @param dst Path de destino, caso nao exista sera criado
 * @return
 *  1 se a copia recursiva foi bem sucedida para todos os ficheiros
 *  0 se não foi bem sucedida
 */
int copiaRecursiva(const char* src, const char* dst);

/**
 * @details O usuario deve garantir a existencia de srcFile e que a diretoria que ira conter dstFile exista
 * @param srcFile path do ficheiro a ser copiado
 * @param dstFile diretoria em que devera ser colocado a copia do ficheiro (já deve contem o propio nome do ficheiro), dst nao pode estar dentro de src ou havera uma copia infinita
 * @return
 *  1 caso a copia tenha sido bem sucedida
 *  0 caso contrario
 */
int copiaFicheiro(const char* srcFile, const char* dstFile);

typedef int (*EntryCallback)(const char *entry, void *ctx);


/**
 * @brief
 * Deve ser garantida a existencia de path e faz skip a . e ..
 * @param func: função do tipo int <func>(const char *entry, void *context) que sera executada por cada diretorio ou pasta dentro do path dado e que recebera como entry o nome desse diretorio/ficheiro e o context dado pelo usuario.
 * @return
 *  - 1 se todo a função acabou bem
 *  - 0 caso contrario
 *  - Esta função tambem falha se a chamada a func falha
 */
int executePerEachEntry(const char* path, EntryCallback func, void* context);

/**
 * @brief Cria todos os diretorios pais se o diretorio caso nao existirem para criar o diretorio dado no path
 * @details Ite
 * @param path
 * @para mode é o mesmo parametro mode passado a mkdir para criar um unico diretorio
 * @return
 *  -> 1 se o diretorio foi criado corretamente
 *  -> 0 se a chamada falhou
 */
int mkdir_p(const char *path, mode_t mode);

/**
 *
 * @param path
 * @return
 *  1 -> Se o diretorio foi removido corretamente
 *  0 -> Caso falhe a remoção do diretorio
 */
int removeDir(const char* path);

/// Reads a given number of bytes from a file descriptor. Will block until all
/// bytes are read, or fail if not all bytes could be read.
/// @param fd File descriptor to read from.
/// @param buffer Buffer to read into.
/// @param size Number of bytes to read.
/// @return On success, returns 1, on end of file, returns 0, on error, returns -1
int read_all(int fd, void *buffer, size_t size);

/// Writes a given number of bytes to a file descriptor. Will block until all
/// bytes are written, or fail if not all bytes could be written.
/// @param fd File descriptor to write to.
/// @param buffer Buffer to write from.
/// @param size Number of bytes to write.
/// @return On success, returns 1, on error, returns -1
int write_all(int fd, const void *buffer, size_t size);
#endif // FILESYSTEM__H