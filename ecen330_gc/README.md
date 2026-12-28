# BYU ECEN 330 Student Template Repository for Game Controller

<!-- ![Build](https://github.com/byu-cpe/ecen330_gc/actions/workflows/ci.yml/badge.svg) -->


```
This software is provided for student assignment use in the Department of
Electrical and Computer Engineering, Brigham Young University, Utah, USA.

Users agree to not re-host, or redistribute the software, in source or binary
form, to other persons or other institutions. Users may modify and use the
source code for personal or educational use.

For questions, contact Scott Lloyd, https://ece.byu.edu/

Lab Repository
To complete the labs for this course, you are provided a repository of starting code, available here: https://github.com/byu-cpe/ecen330_gc.

You can clone this code from GitHub into a sub-directory called ecen330 in your home directory using the following command:

git clone https://github.com/byu-cpe/ecen330_gc ~/ecen330

Editing Source Code
A significant amount of your lab time will be spent editing source code. Visual Studio (VS) Code is available on the lab computers. In a terminal window, you can start VS Code by first changing the directory to a lab. Then run code.

cd ecen330/lab01
code

Building and Running Applications
Applications are built on the host computer before they are download and programmed into the flash memory on the ESP32 processor. The ESP-IDF tools environment must be setup each time a new terminal window is opened to build an application. First, change directories to a lab directory:

cd ecen330/lab01

From within a lab directory, the environment is setup by typing:

source ../myidf.sh

If this doesnt work and myidf isnt installed, run these commands:
```
mkdir -p ~/esp && cd ~/esp
git clone --recursive https://github.com/espressif/esp-idf.git
cd esp-idf
export IDF_TOOLS_PATH="$HOME/.espressif"
./install.sh esp32   # or your target chip, or "all"
```

Or run . ../myidf_mac.sh

After setting up the environment, an application is built by typing:

idf.py build

If it doesnt build, try running this command to remove old artifact and try again:

cd ~/ecen330_gc/labxx
rm -rf build
idf.py build

Make sure a USB cable is connected from the host computer to the ESP32 module. An application is then downloaded and run by typing:

idf.py flash monitor

To escape the ESP monitor and return to the command prompt, type control-] (control key + right bracket).

To add more games in the retro folder, follow these instructions:

Run this command to start the process.
bash
cd ~/ecen330_gc
. ./myidf_mac.sh
cd rom_uploader
idf.py set-target esp32
idf.py -b 460800 flash monitor

When the monitor says Ready:

On your Mac, join the Wi-Fi network GameUploader (password games1234). You'll lose internet while connected, which is expected.
Open http://192.168.4.1 in your browser.
Choose your .nes files from ecen330_gc/retro/roms/nes (you can select them all), click Upload and wait for "Done".

Then press Ctrl+] to exit the monitor and put Retro-Go back:

bash
cd ../retro
esptool -b 460800 -c esp32 write-flash --flash-size detect 0x0 retro-go_1.38.1c_stem-con.img

If the monitor shows an SD mount error instead of Ready, check that the card is fully seated. It may also need FAT32 formatting, which you can do on the lab computer tomorrow. The uploader won't format or erase the card itself.

```
