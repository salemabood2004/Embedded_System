#define F_CPU 1000000UL
#include <avr/io.h>
#include <util/delay.h>

//================= LCD =================//
#define LCD_PORT    PORTC
#define LCD_DDR     DDRC
#define LCD_RS      PC0
#define LCD_EN      PC1

void lcd_pulse_enable(){
	LCD_PORT |= (1<<LCD_EN);
	_delay_us(1);
	LCD_PORT &= ~(1<<LCD_EN);
	_delay_ms(2);
}

void lcd_command(uint8_t cmd){
	LCD_PORT &= ~(1<<LCD_RS);
	LCD_PORT = (LCD_PORT & 0x0F) | (cmd & 0xF0);
	lcd_pulse_enable();
	LCD_PORT = (LCD_PORT & 0x0F) | ((cmd<<4)&0xF0);
	lcd_pulse_enable();
}

void lcd_data(uint8_t data){
	LCD_PORT |= (1<<LCD_RS);
	LCD_PORT = (LCD_PORT & 0x0F) | (data & 0xF0);
	lcd_pulse_enable();
	LCD_PORT = (LCD_PORT & 0x0F) | ((data<<4)&0xF0);
	lcd_pulse_enable();
}

void lcd_init(){
	LCD_DDR |= 0xF3;
	_delay_ms(20);
	lcd_command(0x02);
	lcd_command(0x28);
	lcd_command(0x0C);
	lcd_command(0x06);
	lcd_command(0x01);
}

void lcd_gotoxy(uint8_t x, uint8_t y){
uint8_t pos[] = {0x80,0xC0,0x94,0xD4}; // عناوين شاشة 20x4
lcd_command(pos[y] + x);
}

void lcd_puts(const char* str){
    while(*str) lcd_data(*str++);
}

void int_to_str(uint16_t num, char *buf){
    buf[0] = (num/100)+'0';
    buf[1] = ((num/10)%10)+'0';
    buf[2] = (num%10)+'0';
    buf[3] = 0;
}

//================= Sensors =================//
#define LDR_CH   0
#define TEMP_CH  1
#define MOTION_SW PD0

//================= Outputs =================//
#define LED_LAMP PB0
#define LED_FAN  PB1
#define DOOR_LED PB2
#define BUZZER   PB3

//================= ADC =================//
void adc_init(){
    ADMUX = (1<<REFS0);
    ADCSRA = (1<<ADEN)|(7<<ADPS0);
}

uint16_t adc_read(uint8_t ch){
    ADMUX = (ADMUX & 0xF0) | ch;
    ADCSRA |= (1<<ADSC);
    while(ADCSRA & (1<<ADSC));
    return ADC;
}

//================= IO =================//
void io_init(){
    DDRB = (1<<LED_LAMP)|(1<<LED_FAN)|(1<<DOOR_LED)|(1<<BUZZER);
    PORTB = 0;

    DDRD &= ~(1<<MOTION_SW);
    PORTD |= (1<<MOTION_SW);
}

//================= Main =================//
int main(void){
    io_init();
    adc_init();
    lcd_init();

    uint16_t door_timer = 0;
    char buf[4];

    while(1){
        uint16_t ldr = adc_read(0);
        uint16_t t_adc = adc_read(1);
        float tempC = (t_adc * 5.0 / 1024.0) * 100.0;

        uint8_t motion = !(PIND & (1<<MOTION_SW));

        if(ldr < 250) PORTB |= (1<<LED_LAMP);
        else PORTB &= ~(1<<LED_LAMP);

        if(tempC > 31) PORTB |= (1<<LED_FAN);
        else PORTB &= ~(1<<LED_FAN);

        if(motion) door_timer = 20;

        if(door_timer > 0){
            PORTB |= (1<<DOOR_LED);
            PORTB |= (1<<BUZZER);
            door_timer--;
        }
        else{
            PORTB &= ~(1<<DOOR_LED);
            PORTB &= ~(1<<BUZZER);
        }

        //------------------ LCD 20x4 ------------------//
        lcd_gotoxy(0,0);
        lcd_puts("Temp:");
        int_to_str((uint16_t)tempC, buf);
        lcd_puts(buf);
        lcd_puts("C   Light:");
        int_to_str(ldr, buf);
        lcd_puts(buf);

        lcd_gotoxy(0,1);
        lcd_puts("Lamp:");
        lcd_puts((PORTB&(1<<LED_LAMP))?"ON ":"OFF");
        lcd_puts("  Fan:");
        lcd_puts((PORTB&(1<<LED_FAN))?"ON ":"OFF");

        lcd_gotoxy(0,2);
        lcd_puts("Door:");
        lcd_puts((PORTB&(1<<DOOR_LED))?"OPEN  ":"CLOSE ");
        lcd_puts("Buzz:");
        lcd_puts((PORTB&(1<<BUZZER))?"ON":"OFF");

        lcd_gotoxy(0,3);
        lcd_puts("Motion:");
        lcd_puts(motion?"YES ":"NO  ");

        _delay_ms(250);
    }
}
