#ifndef SONIDOS_H
#define SONIDOS_H

/**
 * @brief Monta la memoria interna donde están los sonidos
 */
bool inicializar_sonidos(void);

/**
 * @brief Reproduce /sonidos/<nombre>.pcm de la memoria interna por el parlante
 * @return false si no existe el archivo
 */
bool reproducir_sonido(const char* nombre);

#endif