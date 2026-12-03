#ifndef POMPE_H_
#define POMPE_H_

#include <stdint.h>

/* Pompe de circulation du chauffe-eau, simulee par la LED LD2 (PA5) */
void	POMPE_Init(void);
void	POMPE_Set(uint8_t on);		// 1 = marche, 0 = arret
uint8_t	POMPE_Get(void);

#endif
