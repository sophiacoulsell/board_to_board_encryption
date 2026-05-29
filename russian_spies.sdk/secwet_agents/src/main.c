#include "xgpio.h"
#include "xil_printf.h"
#include "xparameters.h"
#include "xil_io.h"

#define CUSTOM_IP_BASE XPAR_CUSTOM_AXI_IP_0_S00_AXI_BASEADDR

#define B2B_UART_BASE XPAR_BOARD_TO_BOARD_TX_RX_0_S00_AXI_BASEADDR

#define CHAR_REG   0x00
#define KEY_REG    0x04
#define OUT_REG    0x08

#define TX_DATA_REG     0x00
#define TX_START_REG    0x04
#define TX_STATUS_REG   0x08
#define RX_DATA_REG     0x0C
#define RX_STATUS_REG   0x10
#define RX_CLEAR_REG    0x14



u8 encrypt_or_decrypt_byte(u8 input, u8 key)
{
    Xil_Out32(CUSTOM_IP_BASE + CHAR_REG, input);
    Xil_Out32(CUSTOM_IP_BASE + KEY_REG, key);

    return Xil_In32(CUSTOM_IP_BASE + OUT_REG) & 0xFF;
}

void uart_send_byte(u8 data)
{
    while (Xil_In32(B2B_UART_BASE + TX_STATUS_REG) & 0x1);

    Xil_Out32(B2B_UART_BASE + TX_DATA_REG, data);

    Xil_Out32(B2B_UART_BASE + TX_START_REG, 1);
    Xil_Out32(B2B_UART_BASE + TX_START_REG, 0);

    while (Xil_In32(B2B_UART_BASE + TX_STATUS_REG) & 0x1);
}

u8 uart_receive_byte()
{
    while ((Xil_In32(B2B_UART_BASE + RX_STATUS_REG) & 0x1) == 0);

    u8 data = Xil_In32(B2B_UART_BASE + RX_DATA_REG) & 0xFF;

    Xil_Out32(B2B_UART_BASE + RX_CLEAR_REG, 1);
    Xil_Out32(B2B_UART_BASE + RX_CLEAR_REG, 0);

    return data;
}


void send_encrypted_message(u8 key)
{
    char c;
    char buffer[100];
    int buffer_index = 0;

    xil_printf("Enter message to send: ");

    while (1)
    {
        c = inbyte();

        if (c == '\r' || c == '\n')
            break;

        if (buffer_index < 99)
        {
            xil_printf("%c", c);
            buffer[buffer_index] = c;
            buffer_index++;
        }
    }

    buffer[buffer_index] = '\0';

    xil_printf("\r\nSending encrypted message...\r\n");

    for (int i = 0; i < buffer_index; i++)
    {
        u8 encrypted_char = encrypt_or_decrypt_byte(buffer[i], key);

        uart_send_byte(encrypted_char);

        xil_printf("sent char %c as encrypted byte %02x\r\n",
                   buffer[i],
                   encrypted_char);
    }

    // Send encrypted newline as end-of-message marker
    u8 encrypted_end = encrypt_or_decrypt_byte('\n', key);
    uart_send_byte(encrypted_end);

    xil_printf("Message sent.\r\n\r\n");
}


void receive_encrypted_message(u8 key)
{
    char received_msg[100];
    int index = 0;

    xil_printf("Waiting for encrypted message...\r\n");

    while (index < 99)
    {
        u8 received_encrypted = uart_receive_byte();
        u8 decrypted_char = encrypt_or_decrypt_byte(received_encrypted, key);

        xil_printf("recv %02x -> dec %c\r\n",
                   received_encrypted,
                   decrypted_char);

        if (decrypted_char == '\n')
            break;

        received_msg[index] = decrypted_char;
        index++;
    }

    received_msg[index] = '\0';

    xil_printf("Received decrypted message: %s\r\n\r\n", received_msg);
}

int main()
{
    XGpio gpio;
    char c;

    char buffer[100];
    char encoded[100];
    int buffer_index = 0;

    XGpio_Initialize(&gpio, XPAR_AXI_GPIO_0_DEVICE_ID);

    // Channel 1 is input for switches
    XGpio_SetDataDirection(&gpio, 1, 0xFFFFFFFF);

    while (1)
    {
        xil_printf("Enter message to encrypt: ");

        buffer_index = 0;

        while (1)
        {
            u32 switches = XGpio_DiscreteRead(&gpio, 1);
            u8 key = switches & 0xFF;

            xil_printf("Key used: %d\r\n", key);
            xil_printf("Choose mode: s = send, r = receive: ");

            char mode = inbyte();
            xil_printf("%c\r\n", mode);

            if (mode == 's' || mode == 'S')
            {
                send_encrypted_message(key);
            }
            else if (mode == 'r' || mode == 'R')
            {
                receive_encrypted_message(key);
            }
            else
            {
                xil_printf("Invalid mode. Type s or r.\r\n\r\n");
            }
        }

        buffer[buffer_index] = '\0';

        // Read switches
        u32 switches = XGpio_DiscreteRead(&gpio, 1);

        // Use lower 8 bits as key
        u32 key = switches & 0xFF;

        xil_printf("\r\nOriginal message: %s\r\n", buffer);
        xil_printf("Switch value: %d\r\n", switches);
        xil_printf("Key used: %d\r\n", key);

        // Send each character to custom AXI IP and read encrypted output
        for (int i = 0; i < buffer_index; i++)
        {
            // Encrypt with custom XOR IP
            u8 encrypted_char = encrypt_or_decrypt_byte(buffer[i], key);
            encoded[i] = encrypted_char;

            // Send encrypted byte through custom UART TX
            uart_send_byte(encrypted_char);

            // Receive it back through custom UART RX
            // Requires uart_tx_out_0 physically wired to uart_rx_in_0
            u8 received_encrypted = uart_receive_byte();

            // Decrypt received byte using same XOR IP
            u8 decrypted_char = encrypt_or_decrypt_byte(received_encrypted, key);

            xil_printf("char %c -> enc %02x -> recv %02x -> dec %c\r\n",
                       buffer[i],
                       encrypted_char,
                       received_encrypted,
                       decrypted_char);
        }

        encoded[buffer_index] = '\0';

        xil_printf("Encoded message: ");

        for (int i = 0; i < buffer_index; i++)
        {
            xil_printf("%c", encoded[i]);
        }

        xil_printf("\r\n\r\n");
    }
}
