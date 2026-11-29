#include "spi.h"


void spi1_init(void){
	/*Enable clock access to GPIOA*/
	RCC->AHB1ENR |= GPIOAEN;

	/*Set PA5, PA6, PA7 mode to alternate function*/
	/*PA5*/
	GPIOA->MODER &=~(1U<<10);
	GPIOA->MODER |= (1U<<11);

	/*PA6*/
	GPIOA->MODER &=~(1U<<12);
	GPIOA->MODER |= (1U<<13);

	/*PA7*/
	GPIOA->MODER &=~(1U<<14);
	GPIOA->MODER |= (1U<<15);

	/*Set PA9 as output pin*/
	GPIOA->MODER |= (1U<<18);
	GPIOA->MODER &=~(1U<<19);

	/*Set PA5, PA6, PA7 alternate function type to SPI1 */
	/*PA5*/
	GPIOA->AFR[0] |= (1U<<20);
	GPIOA->AFR[0] &=~(1U<<21);
	GPIOA->AFR[0] |= (1U<<22);
	GPIOA->AFR[0] &=~(1U<<23);

	/*PA6*/
	GPIOA->AFR[0] |= (1U<<24);
	GPIOA->AFR[0] &=~(1U<<25);
	GPIOA->AFR[0] |= (1U<<26);
	GPIOA->AFR[0] &=~(1U<<27);

	/*PA7*/
	GPIOA->AFR[0] |= (1U<<28);
	GPIOA->AFR[0] &=~(1U<<29);
	GPIOA->AFR[0] |= (1U<<30);
	GPIOA->AFR[0] &=~(1u<<31);

}
