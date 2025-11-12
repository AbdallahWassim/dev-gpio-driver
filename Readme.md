# 🧠 Raspberry Pi GPIO Driver

A simple and efficient **Linux kernel module** for controlling GPIO pins on the Raspberry Pi using `/proc` interface.

---

## 🧩 Features

- Lightweight kernel driver for GPIO manipulation  
- `/proc` interface for simple control  
- Compatible with Raspberry Pi OS (any kernel version with headers installed)  
- Example: Turn an LED ON/OFF directly from the command line  

---

## ⚙️ Prerequisites

Before building the driver, ensure your system is ready:

```bash
# 1. Install kernel headers
sudo apt install raspberrypi-kernel-headers -y

# 2. Check current kernel version
uname -r

# 3. Verify that the build system exists
ls /lib/modules/$(uname -r)/build

---

## 🏗️ Build the Driver

to compile the module, simply run :

```bash
make

After a successful build, you should see a file named:

```bash
gpio-driver.ko 

## 🚀 Load the Driver

To install (insert) the module into the kernel:

```bash 
sudo insmod gpio-driver.ko 

## 🔍 Verify Installation

Check if the driver is loaded properly:

```bash
lsmod | grep gpio


or check for the /proc entry:

```bash
ls /proc | grep gpio

## 🧾 System Logs

Check driver logs and messages:

```bash
dmesg | tail -n 20

## 💡 Usage Example

Once installed, the driver creates a /proc/gpio-dr file for user-space control.

```bash
# Turn ON the LED connected to GPIO21
echo "21,1" | sudo tee /proc/gpio-dr

```bash
# Turn OFF the LED
echo "21,0" | sudo tee /proc/gpio-dr

## 🧹 Unload the Driver

To remove the module safely:

```bash
sudo rmmod gpio-driver


Verify it's removed:

```bash
lsmod | grep gpio


## 🧠 Developer Notes

- Ensure the GPIO pin is exported or not used by another service (e.g., gpiochip).

- This driver can be extended to support:

Input mode reading (cat /proc/gpio-dr)

Interrupt handling

Sysfs or character device interfaces

- Always check logs (dmesg) after insert/remove operations.



## 👨‍💻 Author

Wassim Abdallah
Embedded Systems Engineer 
📧 wassim.abdallaheee22@gmail.com
