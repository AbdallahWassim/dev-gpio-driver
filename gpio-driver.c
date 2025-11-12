/**
 * @file gpio-driver.c
 * @brief Raspberry Pi 4 GPIO driver (Linux kernel 5.4+)
 * @details This driver provides basic GPIO control functionality through
 *          the `/proc/gpio-dr` interface, allowing user-space applications
 *          to turn GPIO pins ON/OFF by writing to the proc file.
 * @author
 *         Wassim Abdallah (Embedded Systems Engineer - Pixii Motors)
 * @date
 *         march 12, 2023
 * @version
 *         1.1
 */

#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/slab.h>
#include <asm/io.h>

#define MAX_USER_SIZE 1024

/**
 * @brief GPIO Base Address for different Raspberry Pi models.
 * @note
 *  - Raspberry Pi 4:      0xFE200000  
 *  - Raspberry Pi Zero W: 0x20200000  
 *  - Raspberry Pi 2 & 3 : 0x3F200000
 */
#define BCM2711_GPIO_ADDRESS 0xFE200000

/** @brief Pointer to the /proc file entry */
static struct proc_dir_entry *gpio_proc = NULL;

/** @brief Buffer used for user data exchange */
static char data_buffer[MAX_USER_SIZE + 1] = {0};

/** @brief Base pointer to GPIO registers (after ioremap) */
static unsigned int *gpio_registers = NULL;

/***************************************************************************************************
 * @brief Configure a GPIO pin as output and set it HIGH (turn ON).
 * 
 * @param[in] pin  GPIO pin number to activate.
 * 
 * @details
 *  - Uses the BCM2711 ARM Peripherals memory map.
 *  - Reference: https://pdf1.alldatasheet.com/datasheet-pdf/view/1283902/ETC1/BCM2711.html
 ***************************************************************************************************/
static void gpio_pin_on(unsigned int pin)
{
    unsigned int fsel_index = pin / 10;
    unsigned int fsel_bitpos = pin % 10;
    unsigned int *gpio_fsel = gpio_registers + fsel_index;
    unsigned int *gpio_on_register = (unsigned int *)((char *)gpio_registers + 0x1C);

    *gpio_fsel &= ~(7 << (fsel_bitpos * 3)); /* Clear configuration bits */
    *gpio_fsel |= (1 << (fsel_bitpos * 3));  /* Set pin as output */
    *gpio_on_register |= (1 << pin);         /* Turn ON pin */

    return;
}

/***************************************************************************************************
 * @brief Clear a GPIO pin (turn it OFF).
 * 
 * @param[in] pin  GPIO pin number to deactivate.
 ***************************************************************************************************/
static void gpio_pin_off(unsigned int pin)
{
    unsigned int *gpio_off_register = (unsigned int *)((char *)gpio_registers + 0x28);
    *gpio_off_register |= (1 << pin);
    return;
}

/***************************************************************************************************
 * @brief Read function for /proc/gpio-dr (optional for debug).
 * 
 * @param[in] file Kernel file structure.
 * @param[out] user User-space buffer to copy data into.
 * @param[in] size Requested read size.
 * @param[in,out] off File offset.
 * 
 * @return Number of bytes read, or 0 on failure.
 ***************************************************************************************************/
static ssize_t gpio_read(struct file *file, char __user *user, size_t size, loff_t *off)
{
    return copy_to_user(user, "Hello!\n", 7) ? 0 : 7;
}

/***************************************************************************************************
 * @brief Write handler to control GPIO pins.
 * 
 * @param[in] file Kernel file structure.
 * @param[in] user User-space buffer containing "pin,value".
 * @param[in] size Size of user input.
 * @param[in,out] off File offset.
 * 
 * @return Number of bytes written.
 * 
 * @details
 *  Expected input format:
 *  ```
 *  echo "21,1" > /proc/gpio-dr
 *  echo "21,0" > /proc/gpio-dr
 *  ```
 ***************************************************************************************************/
static ssize_t gpio_write(struct file *file, const char __user *user, size_t size, loff_t *off)
{
    unsigned int pin = UINT_MAX;
    unsigned int value = UINT_MAX;

    memset(data_buffer, 0x0, sizeof(data_buffer));

    if (size > MAX_USER_SIZE)
        size = MAX_USER_SIZE;

    if (copy_from_user(data_buffer, user, size))
        return 0;

    printk(KERN_INFO "[GPIO-DR] Received: %s\n", data_buffer);

    if (sscanf(data_buffer, "%d,%d", &pin, &value) != 2)
    {
        printk(KERN_WARNING "[GPIO-DR] Invalid data format. Expected pin,value\n");
        return size;
    }

    if (pin > 27 || pin < 0)
    {
        printk(KERN_WARNING "[GPIO-DR] Invalid pin number %d\n", pin);
        return size;
    }

    if (value != 0 && value != 1)
    {
        printk(KERN_WARNING "[GPIO-DR] Invalid value %d (expected 0 or 1)\n", value);
        return size;
    }

    printk(KERN_INFO "[GPIO-DR] Pin %d -> Value %d\n", pin, value);

    if (value == 1)
        gpio_pin_on(pin);
    else
        gpio_pin_off(pin);

    return size;
}

/** @brief Define file operations for the /proc interface */
static const struct proc_ops proc_fops = {
    .proc_read = gpio_read,
    .proc_write = gpio_write,
};

/***************************************************************************************************
 * @brief Driver initialization function (called on module insertion).
 * 
 * @return 0 on success, -1 on failure.
 ***************************************************************************************************/
static int __init gpio_driver_init(void)
{
    printk(KERN_INFO "[GPIO-DR] Initializing GPIO Driver\n");

    gpio_registers = (int *)ioremap(BCM2711_GPIO_ADDRESS, PAGE_SIZE);
    if (gpio_registers == NULL)
    {
        printk(KERN_ERR "[GPIO-DR] Failed to map GPIO memory\n");
        return -1;
    }

    gpio_proc = proc_create("gpio-dr", 0666, NULL, &proc_fops);
    if (gpio_proc == NULL)
    {
        iounmap(gpio_registers);
        printk(KERN_ERR "[GPIO-DR] Failed to create /proc entry\n");
        return -1;
    }

    printk(KERN_INFO "[GPIO-DR] Driver successfully loaded\n");
    return 0;
}

/***************************************************************************************************
 * @brief Driver cleanup function (called on module removal).
 ***************************************************************************************************/
static void __exit gpio_driver_exit(void)
{
    printk(KERN_INFO "[GPIO-DR] Exiting GPIO Driver\n");

    if (gpio_proc)
        proc_remove(gpio_proc);

    if (gpio_registers)
        iounmap(gpio_registers);

    printk(KERN_INFO "[GPIO-DR] Cleanup complete\n");
}

/* Register init and exit functions */
module_init(gpio_driver_init);
module_exit(gpio_driver_exit);

/***************************************************************************************************
 * @section Module Metadata
 ***************************************************************************************************/
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Wassim Abdallah <wassim.abdallah@pixiimotors.com>");
MODULE_DESCRIPTION("GPIO driver for Raspberry Pi 4 - Controlled via /proc interface");
MODULE_VERSION("1.1");
