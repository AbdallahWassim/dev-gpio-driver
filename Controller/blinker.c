/**
 * @file blinker.c
 * @brief User-space test program for the Raspberry Pi GPIO driver.
 * @details
 * This simple program demonstrates controlling a GPIO pin (e.g., GPIO 21)
 * through the custom kernel driver `/proc/gpio-dr`. It toggles the pin ON and OFF
 * repeatedly to blink an LED connected to that pin.
 *
 * @note
 * Make sure the driver `gpio-driver.ko` is installed and running before executing this program.
 * @see echo "21,1" > /proc/gpio-dr
 * @see echo "21,0" > /proc/gpio-dr
 *
 * @author
 * Wassim Abdallah (Embedded Systems Engineer)
 *
 * @date
 * march 12, 2023
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>

/**
 * @brief Main function to toggle a GPIO pin via the kernel driver.
 *
 * @return int Returns 0 on successful execution, -1 on error.
 */
int main(void)
{
    int fd = open("/proc/gpio-dr", O_RDWR);

    if (fd < 0)
    {
        perror("Failed to open /proc/gpio-dr");
        return -1;
    }

    printf("🔆 Starting GPIO LED blinker on GPIO21...\n");

    while (1)
    {
        if (write(fd, "21,1", 4) < 0)
        {
            perror("Failed to turn ON LED");
            close(fd);
            return -1;
        }

        usleep(300000); // 300 ms delay

        if (write(fd, "21,0", 4) < 0)
        {
            perror("Failed to turn OFF LED");
            close(fd);
            return -1;
        }

        usleep(300000); // 300 ms delay
    }

    close(fd);
    return 0;
}
