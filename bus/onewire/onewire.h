#ifndef ONEWIRE_H_
#define ONEWIRE_H_

#include <stdint.h>
#include <stm32f446xx.h>

/* Broche utilisee pour le bus One-Wire */
typedef struct {
	GPIO_TypeDef*	port;		// GPIO Port : GPIOA, GPIOB...
	uint16_t		pin;		// GPIO Pin : 0 a 15
} ONEWIRE_PINOUT;

/* Etat de l'algorithme SEARCH ROM (a mettre a 0 avant la 1re recherche) */
typedef struct {
	uint8_t	rom[8];
	int		lastDiscrepancy;
	uint8_t	lastDevice;
} ONEWIRE_SEARCH;

/* Commandes ROM du protocole One-Wire */
#define ONEWIRE_MATCH_ROM	0x55
#define ONEWIRE_SKIP_ROM	0xCC
#define ONEWIRE_SEARCH_ROM	0xF0

void	ONEWIRE_Init(ONEWIRE_PINOUT* oneWire_Pinout);

/* 4 operations de base (figure 2 du sujet) */
uint8_t	ONEWIRE_Reset(ONEWIRE_PINOUT* oneWire_Pinout);		// 1 = au moins un esclave present
void	ONEWIRE_WriteBit0(ONEWIRE_PINOUT* oneWire_Pinout);
void	ONEWIRE_WriteBit1(ONEWIRE_PINOUT* oneWire_Pinout);
uint8_t	ONEWIRE_ReadBit(ONEWIRE_PINOUT* oneWire_Pinout);

/* Octets (bit de poids faible en premier) */
void	ONEWIRE_WriteByte(ONEWIRE_PINOUT* oneWire_Pinout, uint8_t data);
uint8_t	ONEWIRE_ReadByte(ONEWIRE_PINOUT* oneWire_Pinout);

/* Adressage des esclaves (bus multi-esclaves) */
void	ONEWIRE_SkipRom(ONEWIRE_PINOUT* oneWire_Pinout);
void	ONEWIRE_MatchRom(ONEWIRE_PINOUT* oneWire_Pinout, const uint8_t rom[8]);
uint8_t	ONEWIRE_Search(ONEWIRE_PINOUT* oneWire_Pinout, ONEWIRE_SEARCH* s);		// 1 = un ROM trouve

/* Divers */
void	ONEWIRE_StrongPullUp(ONEWIRE_PINOUT* oneWire_Pinout, uint32_t ms);		// alimentation parasite
uint8_t	ONEWIRE_CRC8(const uint8_t* data, uint8_t len);

#endif
