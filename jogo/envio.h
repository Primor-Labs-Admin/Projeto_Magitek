/* Um POST de formulario por vez, numa linha de execucao propria. Nao segue redirecionamentos, nao guarda nada e nunca tenta de novo. */
#ifndef JOGO_ENVIO_H
#define JOGO_ENVIO_H
#include <stdbool.h>
/* DUVIDA: o pedido saiu, mas a resposta nao veio inteira; pode ter chegado ou nao */
typedef enum { ENVIO_LIVRE, ENVIO_INDO, ENVIO_CHEGOU, ENVIO_FALHOU, ENVIO_DUVIDA } Envio;
/* chegou = resposta 200 com este texto dentro; o 200 sozinho nao vale */
bool envio_comeca(const char* url, const char* corpo, const char* recebido);
Envio envio_estado(void);  /* o resultado aparece uma vez so; depois volta a ENVIO_LIVRE */
#endif
