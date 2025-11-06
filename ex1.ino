#include <avr/io.h>
#include <stdlib.h>
#include <avr/interrupt.h>
 
 
// Definições dos LEDs e botões
#define BOTAORESET (1 << PD2) // Botão de Reset
#define LED (1 << PB3)     // LED vermelho
#define LED2 (1 << PB4)    // LED verde
#define LED3 (1 << PC5)    // LED erro (vermelho fixo)
#define LED4 (1 << PD3)    // LED amarelo
#define LED5 (1 << PD4)    // LED acerto (verde fixo)
#define BOTAO (1 << PB2)   // Botão vermelho
#define BOTAO2 (1 << PB1)  // Botão verde
#define BOTAO3 (1 << PB0)  // Botão amarelo
#define BUZZER (1 << PB5)  // Definindo o pino do buzzer (PB5)
 
 
// Protótipo da função configureLevel
//void configureLevel();
 
// Variáveis globais
volatile char uartReceived = '\0';  // Caractere recebido via UART
volatile int timerCount = 0;        // Contador do timer
volatile int resetFlag = 0;         // Flag para reiniciar o jogo
int sequenceLength = 1;             // Comprimento da sequência atual
char currentSequence[10];           // Sequência gerada dinamicamente
int gameActive = 0;                 // Flag para indicar que o jogo está ativo
int levelTimeout = 1000;            // Tempo máximo de resposta (milissegundos)


ISR(INT0_vect){
  timerCount = 1000000;
}
 
// Configuração da UART
void UART_Init(unsigned int ubrr) {
    UBRR0H = (unsigned char)(ubrr >> 8);
    UBRR0L = (unsigned char)ubrr;
    UCSR0B = (1 << RXEN0) | (1 << TXEN0) | (1 << RXCIE0);  // Habilita RX, TX e interrupção de recepção
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);                // 8 bits de dados
    sei();                                                 // Habilita interrupções globais
}
 
// Envia uma mensagem via UART
void UART_Transmit(const char *data) {
    while (*data) {
        while (!(UCSR0A & (1 << UDRE0)));  // Aguarda buffer livre
        UDR0 = *data;                      // Envia o dado
        data++;
    }
}
 
// Configuração do Timer 0
void ConfigTimer0() {
    TCCR0A |= (1 << WGM01);               // Configura o modo CTC
    TCCR0B |= (1 << CS02) | (1 << CS00);  // Divisor de clock = 1024
    OCR0A = 156;                          // Gera interrupção a cada 10ms
    TIMSK0 |= (1 << OCIE0A);              // Habilita interrupção do Timer 0
    sei();                                // Habilita interrupções globais
}
 
// Reseta o jogo para o estado inicial
void resetCircuit() {
    PORTB &= ~(LED + LED2);
    PORTC &= ~LED3;
    PORTD &= ~(LED4 + LED5);
    sequenceLength = 1;
    timerCount = 0;
    resetFlag = 0;
    gameActive = 0;
}
 
// Inicializa a semente do gerador de números aleatórios
void initRandomSeed() {
    srand(timerCount);  // Usa o valor do timerCount como semente para o rand()
}
 
// Gera um passo adicional na sequência
void addToSequence() {
    int randomLed = rand() % 3;  // Gera número aleatório entre 0 e 2
    currentSequence[sequenceLength - 1] = (randomLed == 0) ? 'r' : (randomLed == 1) ? 'g' : 'y';
}
 
// Mostra a sequência acumulada
void showSequence() {
    for (int i = 0; i < sequenceLength; i++) {
        if (currentSequence[i] == 'r') {
            PORTB |= LED;  // Liga o LED vermelho
            PORTB |= BUZZER;  // Liga o buzzer
            _delay_ms(10);   // Aguarda 500ms com o buzzer ligado
            PORTB &= ~BUZZER; // Desliga o buzzer
            _delay_ms(500);  // Usa _delay_ms apenas para visualização
            PORTB &= ~LED;  // Desliga o LED vermelho
        } else if (currentSequence[i] == 'g') {
            PORTB |= LED2;  // Liga o LED verde
                        PORTB |= BUZZER;  // Liga o buzzer
            _delay_ms(150);   // Aguarda 500ms com o buzzer ligado
            PORTB &= ~BUZZER; // Desliga o buzzer
            _delay_ms(500);  // Usa _delay_ms apenas para visualização
            PORTB &= ~LED2;  // Desliga o LED verde
        } else if (currentSequence[i] == 'y') {
            PORTD |= LED4;  // Liga o LED amarelo
                        PORTB |= BUZZER;  // Liga o buzzer
            _delay_ms(300);   // Aguarda 500ms com o buzzer ligado
            PORTB &= ~BUZZER; // Desliga o buzzer
            _delay_ms(500);  // Usa _delay_ms apenas para visualização
            PORTD &= ~LED4;  // Desliga o LED amarelo
        }
        _delay_ms(250);  // Pausa entre os LEDs
    }
}
 
// Valida a sequência inserida pelo jogador
int validateSequence() {
    for (int i = 0; i < sequenceLength; i++) {
        char expected = currentSequence[i];
        char input = '\0';
 
        timerCount = 0;  // Reseta o contador do timer para aguardar interação
 
        // Aguarda um botão ser pressionado
        while (input == '\0') {
            if (PINB & BOTAO) {
                input = 'r';  // Botão vermelho
                // Toca o buzzer para indicar sucesso
                PORTB |= BUZZER;  // Liga o buzzer
                _delay_ms(10);   // Aguarda 500ms com o buzzer ligado
                PORTB &= ~BUZZER; // Desliga o buzzer
                PORTB |= LED;
            } else if (PINB & BOTAO2) {
                input = 'g';  // Botão verde
                PORTB |= BUZZER;  // Liga o buzzer
                _delay_ms(150);   // Aguarda 500ms com o buzzer ligado
                PORTB &= ~BUZZER; // Desliga o buzzer
                PORTB |= LED2;
            } else if (PINB & BOTAO3) {
                PORTB |= BUZZER;  // Liga o buzzer
                _delay_ms(300);   // Aguarda 500ms com o buzzer ligado
                PORTB &= ~BUZZER; // Desliga o buzzer
                input = 'y';  // Botão amarelo
                PORTD |= LED4;
            }
 
            if (input != '\0') {
                _delay_ms(500);  // Mantém o LED aceso por um momento
                PORTB &= ~(LED + LED2);  // Desliga LEDs vermelhos e verdes
                PORTD &= ~LED4;          // Desliga LED amarelo
            }
 
            // Verifica se o tempo máximo foi atingido
            if (timerCount >= levelTimeout) {
                resetFlag = 1;
                return 0;  // Tempo esgotado, jogador falhou
            }
        }
 
        if (input != expected) return 0;  // Falha na validação
    }
    return 1;  // Sequência validada corretamente
}
 
// Mostra o resultado ao jogador
void showResult(int success) {
    if (success) {
        // Parabéns, você completou o jogo
        for (int i = 0; i < 3; i++) {
            PORTD |= LED5;  // Pisca o LED verde (acerto)
            _delay_ms(500);
            PORTD &= ~LED5;
            _delay_ms(500);
        }
 
    } else {
        // Falhou no jogo
        if (resetFlag == 1) {
            UART_Transmit("Programa encerrado! Tente novamente.\nSelecione um nível (1, 2 ou 3) para jogar novamente.\n");
            for (int i = 0; i < 3; i++) {
                PORTC |= LED3;  // Pisca o LED vermelho (erro)
                _delay_ms(500);
                PORTC &= ~LED3;
                _delay_ms(500);
            }
        } else{
            UART_Transmit("Você errou! Tente novamente.\nSelecione um nível (1, 2 ou 3) para jogar novamente.\n");
            for (int i = 0; i < 3; i++) {
                PORTC |= LED3;  // Pisca o LED vermelho (erro)
                _delay_ms(500);
                PORTC &= ~LED3;
                _delay_ms(500);
            }
        }
    }
}
 
// Configura e joga o nível selecionado
void configureLevel() {
    int maxSequence = 0;
 
    // Determina o número máximo de sequências dependendo do nível
    if (uartReceived == '1') {
        maxSequence = 3;
        levelTimeout = 1000;  // 10 segundos para o nível 1
    } else if (uartReceived == '2') {
        maxSequence = 7;
        levelTimeout = 750;  // 7,5 segundos para o nível 2
    } else if (uartReceived == '3') {
        maxSequence = 12;
        levelTimeout = 500;  // 5 segundos para o nível 3
    }
 
    // Inicia o jogo
    gameActive = 1;
    while (gameActive && sequenceLength <= maxSequence) {
        addToSequence();
        showSequence();
 
        if (!validateSequence()) {
            showResult(0);
            gameActive = 0;  // Termina o jogo em caso de erro
            return;
        }
 
        showResult(1);   // Mostra sucesso
        sequenceLength++;  // Incrementa o tamanho da sequência
    }
 
    if (sequenceLength > maxSequence) {
        // Jogador completou o nível
        for (int i = 0; i < 3; i++) {
            PORTD |= LED5 | LED4;  // Liga LED de acerto e amarelo
            PORTB |= LED | LED2;         // Liga LED verde fixo
            _delay_ms(500);
            PORTD &= ~(LED5 | LED4);  // Desliga LED de acerto e amarelo
            PORTB &= ~(LED | LED2);           // Desliga LED verde fixo
            _delay_ms(500);
        }
        showResult(1);
        UART_Transmit("Você completou o nível com sucesso!\nSelecione um nível (1, 2 ou 3) para jogar novamente.\n");
    }
}
 
// Interrupção do Timer 0
ISR(TIMER0_COMPA_vect) {
    timerCount++;
}
 
// Interrupção da UART
ISR(USART_RX_vect) {
    uartReceived = UDR0;
}
 
// Função principal
int main() {
    DDRB = LED + LED2 + BUZZER;
    DDRD = LED5 | LED4;
    DDRC = LED3;

    EICRA = 0b00000010;
    EIMSK = 0b00000001;
    sei();

 
    UART_Init(103);
    ConfigTimer0();
 
    UART_Transmit("Bem-vindo ao Jogo de Memória!\n");
    UART_Transmit("Pressione 1, 2 ou 3 para selecionar o nível.\n");
 
    while (1) {
        if (resetFlag) {
            resetCircuit();
            UART_Transmit("Selecione um nível (1, 2 ou 3) para reiniciar.\n");
            resetFlag = 0;
        }
 
        if (uartReceived >= '1' && uartReceived <= '3') {
            initRandomSeed();  // Inicializa o gerador de números aleatórios
            configureLevel();
            resetCircuit();
            uartReceived = '\0';
        } else if (uartReceived != '\0') {
            UART_Transmit("Caractere inválido! Selecione 1, 2 ou 3.\n");
            uartReceived = '\0';
        }
    }
}