#include "rc522_misra_test.h"

#include <avr/io.h>
#include <util/delay.h>

#include <stddef.h>
#include <stdint.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define RC522_SS_DDR DDRB
#define RC522_SS_PORT PORTB
#define RC522_SS_BIT (2U)

#define RC522_RST_DDR DDRB
#define RC522_RST_PORT PORTB
#define RC522_RST_PIN PB1

#define RC522_FIFO_LENGTH (64U)
#define RC522_RECEIVE_BUFFER_LENGTH (64U)

typedef enum
{
    RC522_OK = 0,
    RC522_ERROR = 1
} rc522_status_t;

static uint8_t rc522_read_register(uint8_t address);
static rc522_status_t rc522_write_register(uint8_t address, uint8_t value);
static rc522_status_t rc522_write_register_pair(
    uint8_t address,
    uint8_t data[],
    uint8_t length);
static rc522_status_t rc522_read_register_pair(
    uint8_t address,
    uint8_t data[],
    uint8_t length);
static rc522_status_t rc522_read_card_uid(void);
static rc522_status_t rc522_read_card_status(void);
static void rc522_reset(void);
static void rc522_initialize(void);
static void rc522_uart_initialize(void);
static void rc522_uart_send_char(char value);
static void rc522_uart_send_text(const char *text);
static void rc522_uart_send_hex_byte(uint8_t value);
static void rc522_print_uid(void);
static void rc522_spi_initialize(void);
static uint8_t rc522_spi_transfer(uint8_t value);

static uint8_t uid_buffer[10U];
static uint8_t uid_length;

static void rc522_spi_initialize(void)
{
    RC522_SS_DDR |= (1U << RC522_SS_BIT);
    RC522_SS_PORT |= (1U << RC522_SS_BIT);

    DDRB |= (1U << DDB3) | (1U << DDB5);
    DDRB &= ~(1U << DDB4);
    PORTB &= ~(1U << DDB4);

    SPCR = (1U << SPE) | (1U << MSTR) | (1U << SPR0);
    SPSR = 0U;
}

static uint8_t rc522_spi_transfer(uint8_t value)
{
    SPDR = value;
    while ((SPSR & (1U << SPIF)) == 0U)
    {
    }
    return SPDR;
}

static void rc522_uart_initialize(void)
{
    UCSR0A = 0U;
    UCSR0B = (1U << TXEN0);
    UCSR0C = (1U << UCSZ01) | (1U << UCSZ00);
    UBRR0 = 103U;
}

static void rc522_uart_send_char(char value)
{
    while ((UCSR0A & (1U << UDRE0)) == 0U)
    {
    }
    UDR0 = (uint8_t)value;
}

static void rc522_uart_send_text(const char *text)
{
    uint16_t index;

    if (text == NULL)
    {
        return;
    }

    index = 0U;
    while (text[index] != '\0')
    {
        rc522_uart_send_char(text[index]);
        index++;
    }
}

static void rc522_uart_send_hex_byte(uint8_t value)
{
    const char digits[] = "0123456789ABCDEF";

    rc522_uart_send_char(digits[(value >> 4U) & 0x0FU]);
    rc522_uart_send_char(digits[value & 0x0FU]);
}

static uint8_t rc522_read_register(uint8_t address)
{
    uint8_t result;

    RC522_SS_PORT &= ~(1U << RC522_SS_BIT);
    (void)rc522_spi_transfer((address << 1U) | 0x80U);
    result = rc522_spi_transfer(0x00U);
    RC522_SS_PORT |= (1U << RC522_SS_BIT);

    return result;
}

static rc522_status_t rc522_write_register(uint8_t address, uint8_t value)
{
    rc522_status_t status;

    RC522_SS_PORT &= ~(1U << RC522_SS_BIT);
    (void)rc522_spi_transfer(address << 1U);
    (void)rc522_spi_transfer(value);
    RC522_SS_PORT |= (1U << RC522_SS_BIT);

    status = RC522_OK;
    return status;
}

static rc522_status_t rc522_write_register_pair(
    uint8_t address,
    uint8_t data[],
    uint8_t length)
{
    uint8_t index;

    if (data == NULL)
    {
        return RC522_ERROR;
    }
    if (length == 0U)
    {
        return RC522_ERROR;
    }

    RC522_SS_PORT &= ~(1U << RC522_SS_BIT);
    (void)rc522_spi_transfer(address << 1U);
    for (index = 0U; index < length; index++)
    {
        (void)rc522_spi_transfer(data[index]);
    }
    RC522_SS_PORT |= (1U << RC522_SS_BIT);

    return RC522_OK;
}

static rc522_status_t rc522_read_register_pair(
    uint8_t address,
    uint8_t data[],
    uint8_t length)
{
    uint8_t index;

    if (data == NULL)
    {
        return RC522_ERROR;
    }
    if (length == 0U)
    {
        return RC522_ERROR;
    }

    RC522_SS_PORT &= ~(1U << RC522_SS_BIT);
    (void)rc522_spi_transfer((address << 1U) | 0x80U);
    for (index = 0U; index < length; index++)
    {
        data[index] = rc522_spi_transfer(0x00U);
    }
    RC522_SS_PORT |= (1U << RC522_SS_BIT);

    return RC522_OK;
}

static void rc522_reset(void)
{
    RC522_RST_DDR |= (1U << RC522_RST_PIN);
    RC522_RST_PORT |= (1U << RC522_RST_PIN);
    _delay_ms(10U);
    RC522_RST_PORT &= ~(1U << RC522_RST_PIN);
    _delay_ms(10U);
    RC522_RST_PORT |= (1U << RC522_RST_PIN);
    _delay_ms(10U);

    (void)rc522_write_register(0x01U, 0x0FU);
    _delay_ms(50U);
}

static void rc522_initialize(void)
{
    (void)rc522_write_register(0x2AU, 0x8DU);
    (void)rc522_write_register(0x2BU, 0x3DU);
    (void)rc522_write_register(0x2CU, 0x00U);
    (void)rc522_write_register(0x2DU, 0x30U);
    (void)rc522_write_register(0x2EU, 0x00U);
    (void)rc522_write_register(0x2FU, 0x11U);
    (void)rc522_write_register(0x15U, 0x40U);
    (void)rc522_write_register(0x11U, 0x3DU);

    {
        uint8_t value = rc522_read_register(0x14U);
        value |= 0x03U;
        (void)rc522_write_register(0x14U, value);
    }
}

static rc522_status_t rc522_read_card_status(void)
{
    rc522_status_t status;
    uint8_t command_buffer[1U];
    uint8_t value;

    command_buffer[0U] = 0x26U;

    (void)rc522_write_register(0x02U, 0x80U);
    status = rc522_write_register_pair(0x09U, command_buffer, 1U);
    if (status != RC522_OK)
    {
        return RC522_ERROR;
    }

    (void)rc522_write_register(0x04U, 0x7FU);
    (void)rc522_write_register(0x0DU, 0x00U);
    (void)rc522_write_register(0x01U, 0x0CU);
    (void)rc522_write_register(0x0DU, 0x87U);

    for (uint16_t attempt = 0U; attempt < 500U; attempt++)
    {
        value = rc522_read_register(0x04U);
        if ((value & 0x30U) != 0U)
        {
            break;
        }
        _delay_us(50U);
    }

    value = rc522_read_register(0x04U);
    if ((value & 0x01U) != 0U)
    {
        status = RC522_ERROR;
    }
    else
    {
        status = RC522_OK;
    }

    (void)rc522_write_register(0x04U, 0x7FU);
    (void)rc522_write_register(0x0DU, 0x00U);

    return status;
}

static rc522_status_t rc522_read_card_uid(void)
{
    uint8_t command_buffer[2U];
    uint8_t response_buffer[5U];
    uint8_t result_value;
    uint8_t value;

    uid_length = 0U;

    command_buffer[0U] = 0x93U;
    command_buffer[1U] = 0x20U;

    (void)rc522_write_register(0x04U, 0x7FU);
    (void)rc522_write_register(0x09U, 0x00U);
    (void)rc522_write_register(0x0DU, 0x00U);
    (void)rc522_write_register(0x02U, 0x80U);

    if (rc522_write_register_pair(0x09U, command_buffer, 2U) != RC522_OK)
    {
        return RC522_ERROR;
    }

    (void)rc522_write_register(0x01U, 0x0CU);
    (void)rc522_write_register(0x0DU, 0x87U);

    for (uint16_t attempt = 0U; attempt < 500U; attempt++)
    {
        value = rc522_read_register(0x04U);
        if ((value & 0x30U) != 0U)
        {
            break;
        }
        _delay_us(50U);
    }

    result_value = rc522_read_register(0x04U);
    if ((result_value & 0x01U) != 0U)
    {
        (void)rc522_write_register(0x04U, 0x7FU);
        return RC522_ERROR;
    }

    (void)rc522_read_register_pair(
        0x09U,
        response_buffer,
        5U);

    if (rc522_read_register(0x0AU) < 5U)
    {
        (void)rc522_write_register(0x04U, 0x7FU);
        return RC522_ERROR;
    }

    uid_length = 4U;
    for (uint8_t index = 0U; index < 4U; index++)
    {
        uid_buffer[index] = response_buffer[index];
    }

    (void)rc522_write_register(0x04U, 0x7FU);
    (void)rc522_write_register(0x0DU, 0x00U);
    return RC522_OK;
}

static void rc522_print_uid(void)
{
    uint8_t index;

    rc522_uart_send_text("UID: ");
    for (index = 0U; index < uid_length; index++)
    {
        rc522_uart_send_hex_byte(uid_buffer[index]);
        if (index < (uid_length - 1U))
        {
            rc522_uart_send_char(' ');
        }
    }
    rc522_uart_send_text("\r\n");
}

void rc522_test_setup(void)
{
    uid_length = 0U;
    rc522_spi_initialize();
    rc522_uart_initialize();
    rc522_reset();
    rc522_initialize();

    rc522_uart_send_text("RC522 C test on Arduino Uno\r\n");
    rc522_uart_send_text("Version=");
    rc522_uart_send_hex_byte(rc522_read_register(0x37U));
    rc522_uart_send_text("\r\n");
    rc522_uart_send_text("Tap a card or tag.\r\n");
}

void rc522_test_loop(void)
{
    rc522_status_t card_status;

    card_status = rc522_read_card_status();
    if (card_status == RC522_OK)
    {
        if (rc522_read_card_uid() == RC522_OK)
        {
            rc522_print_uid();
            _delay_ms(500U);
        }
    }
    else
    {
        _delay_ms(50U);
    }
}
