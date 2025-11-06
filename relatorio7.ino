#include <avr/io.h>
#include <avr/interrupt.h>

// Na interrupção PCINT0
ISR(PCINT0_vect)
{
    /* CÓDIGO QUE VAI RODAR
    NA INTERRUPÇÃO DO PCINT0 */
}

// Na interrupção PCINT1
ISR(PCINT1_vect)
{
    /* CÓDIGO QUE VAI RODAR
    NA INTERRUPÇÃO DO PCINT1 */
}

// Na interrupção PCINT2
ISR(PCINT2_vect)
{
    /* CÓDIGO QUE VAI RODAR
    NA INTERRUPÇÃO DO PCINT2 */
}

int main(void)
{
    // Habilita interrupção no grupo PCINT2
    PCICR |= (1 << PCIE2);

    // Habilita PCINT no pino PD4 -> PCINT20
    PCMSK2 |= (1 << PCINT20);

    // Habilita interrupções globais
    sei();

    // Super loop
    for (;;)
    {
        /* CÓDIGO QUE VAI RODAR
        SEMPRE / SUPER-LOOP */
    }

    return 0;
}
