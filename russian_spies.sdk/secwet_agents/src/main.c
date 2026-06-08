#include "xgpio.h"
#include "xil_printf.h"
#include "xparameters.h"
#include "xil_io.h"
#include "xuartlite_l.h"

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

int uart_has_byte()
{
    return (Xil_In32(B2B_UART_BASE + RX_STATUS_REG) & 0x1);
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

        if (c == '\b' || c == 0x7F)
           {
               if (buffer_index > 0)
               {
                   buffer_index--;

                   // Visually erase the character in PuTTY
                   xil_printf("\b \b");
               }

               continue;
           }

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

unsigned long long power_mod(unsigned long long base, unsigned long long exp, unsigned long long mod) {
    unsigned long long result = 1;
    base = base % mod; // Update base if it is greater than or equal to mod

    while (exp > 0) {
        // If exp is odd, multiply base with the result
        if (exp % 2 == 1) {
            result = (result * base) % mod;
        }
        // exp must be even now, shift or divide by 2
        exp = exp >> 1;
        base = (base * base) % mod;
    }
    return result;
}

char choose_mode()
{
    char my_mode;
    u8 their_mode;

    xil_printf("Choose your mode: s = send, r = receive. Waiting for either your input or the other board's mode: ");

    while (1)
    {
        if (uart_has_byte())
        {
            their_mode = uart_receive_byte();

            if (their_mode == 'S' || their_mode == 's')
            {
                my_mode = 'r';

                xil_printf("\r\nOther board chose SEND.\r\n");
                xil_printf("You are now RECEIVE.\r\n");

                return my_mode;
            }
            else if (their_mode == 'R' || their_mode == 'r')
            {
                my_mode = 's';

                xil_printf("\r\nOther board chose RECEIVE.\r\n");
                xil_printf("You are now SEND.\r\n");

                return my_mode;
            }
            else
            {
                xil_printf("\r\nReceived invalid mode from other board: %c\r\n", their_mode);
            }
        }

        if (XUartLite_IsReceiveEmpty(STDIN_BASEADDRESS) == 0)
        {
            my_mode = inbyte();
            xil_printf("%c\r\n", my_mode);

            if (my_mode == 'S' || my_mode == 's' ||
                my_mode == 'R' || my_mode == 'r')
            {
                uart_send_byte(my_mode);

                xil_printf("You chose: %c\r\n", my_mode);

                return my_mode;
            }
            else
            {
                xil_printf("Invalid mode. Type s or r.\r\n");
            }
        }
    }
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

    unsigned long long p = 29;
    unsigned long long g = 3;

    while (1)
    {


        buffer_index = 0;

        while (1)
        {
        	xil_printf("Set your private key via the first 8 switches on your FPGA. Hit enter when ready.\r\n");

        	char ready;
			while (1)
			{
				ready = inbyte();
				if (ready == '\r' || ready == '\n')
					break;
			}

			// read personal private key from switches
			u32 switches = XGpio_DiscreteRead(&gpio, 1);
			u8 my_private_key = switches & 0xFF;

			if (my_private_key == 0)
			{
				my_private_key = 1;
				xil_printf("Private key was 0, using 1 instead.\r\n");
			}

			xil_printf("Private key used: %d\r\n", my_private_key);

			xil_printf("Performing secure Diffie Hellman key exchange...\r\n");

			// derive personal public key from personal private key
			u8 my_public_key = power_mod(g, my_private_key, p);

			// exchange public keys
			uart_send_byte(my_public_key);
			u8 their_public_key = uart_receive_byte();

			// compute shared secret
			unsigned long long shared_key = power_mod(their_public_key, my_private_key, p);
			xil_printf("Secure connection established.\r\n");

			// begin sending
			char my_mode = choose_mode();

			if (my_mode == 's' || my_mode == 'S')
			    send_encrypted_message(shared_key);
			else if (my_mode == 'r' || my_mode == 'R')
			    receive_encrypted_message(shared_key);
		}
    }
}
