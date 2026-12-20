/**
 * @file CodeUno-Jet.ino
 * @brief USB Serial text test sketch for Arduino Uno (MISRA C:2012 compliant).
 */

#include <Arduino.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define SERIAL_BAUD_RATE  (9600UL)
#define CMD_BUFFER_SIZE   (32U)

static char    g_cmd_buffer[CMD_BUFFER_SIZE];
static uint8_t g_cmd_length   = 0U;
static bool    g_cmd_overflow = false;

static void process_command(const char * const command)
{
    if (command != NULL)
    {
        if (strcmp(command, "OPEN") == 0)
        {
            (void)Serial.println(F("ACK:OPEN"));
        }
        else if (strcmp(command, "PING") == 0)
        {
            (void)Serial.println(F("ACK:PONG"));
        }
        else
        {
            (void)Serial.print(F("ERR:UNKNOWN:"));
            (void)Serial.println(command);
        }
    }
}

void setup(void)
{
    Serial.begin(SERIAL_BAUD_RATE);
    g_cmd_length = 0U;
    g_cmd_overflow = false;
    (void)Serial.println(F("READY"));
}

void loop(void)
{
    int16_t raw_byte;
    char incoming;

    while (Serial.available() > 0)
    {
        raw_byte = (int16_t)Serial.read();
        if (raw_byte >= 0)
        {
            incoming = (char)raw_byte;

            if (incoming == '\r')
            {
                /* Ignore carriage return */
            }
            else if (incoming == '\n')
            {
                if (g_cmd_overflow == true)
                {
                    (void)Serial.println(F("ERR:TOO_LONG"));
                }
                else if (g_cmd_length > 0U)
                {
                    g_cmd_buffer[g_cmd_length] = '\0';
                    process_command(g_cmd_buffer);
                }
                else
                {
                    /* Empty line ignored */
                }

                g_cmd_length = 0U;
                g_cmd_overflow = false;
            }
            else
            {
                if (g_cmd_overflow == false)
                {
                    if (g_cmd_length < (uint8_t)(CMD_BUFFER_SIZE - 1U))
                    {
                        g_cmd_buffer[g_cmd_length] = incoming;
                        g_cmd_length++;
                    }
                    else
                    {
                        g_cmd_overflow = true;
                    }
                }
            }
        }
    }
}
