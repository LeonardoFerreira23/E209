ISR(INT0_vect)
{
    // Inverte a saída no pino 7 (PD7)
    PORTD ^= (1 << PD7);
}

int main(void)
{
    // Configuração dos pinos 7 (PD7) e 6 (PD6) como saídas
    DDRD |= (1 << PD7) | (1 << PD6);

    // Habilita o resistor interno de pull-up no pino 2 (PD2)
    PORTD |= (1 << PD2);

    // Configura a interrupção externa 0 (INT0) para borda de descida
    EICRA |= (1 << ISC01);      // ISC01 = 1 (borda de descida)
    EICRA &= ~(1 << ISC00);     // ISC00 = 0

    // Habilita a interrupção externa 0 (INT0)
    EIMSK |= (1 << INT0);

    // Habilita a interrupção global
    sei();

    // Super loop
    while (1)
    {
        // Inverte a saída no pino 6 (PD6)
        PORTD ^= (1 << PD6);
          
    }

    return 0;
}
