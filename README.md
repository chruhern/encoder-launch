Encoder Launch: Physics-Based Game
Encoder Launch is an innovative physics-based "launch-and-destroy" game that combines advanced sensor technology with interactive gameplay. Players control the shot power and angle of a digital projectile to strategically launch and hit targets. Leveraging components such as the flex sensor fitted to a glove, rotary encoder, IMU, PIC32 OLED display, and speaker, Encoder Launch offers a gaming experience that bridges the gap between physical interaction and digital gameplay.
Features
* Control shot power using a flex sensor glove.
* Adjust shot angle with a rotary encoder or IMU.
* Display game graphics on a high-resolution OLED display.
* Enhance gameplay with immersive sound effects through the speaker.
Installation
1. Clone the repository to your local machine:
git clone https://git.ucsc.edu/ece167_master/winter-2024/encoder-launch.git
2. Connect hardware components according to the provided schematics:
  

Fig. 0 Block Diagram of Project 
  

Fig. 1 Wiring Diagram of Speaker
  

Fig 2: Rotary Encoder Wiring Diagram 
  

Fig 3: BNO055 Wiring Diagram 
Usage
1. Run the game software Final_Project.x located in the Final_Project folder on your PIC32 microcontroller using MPLABX’s Make and Program Device button
          
2. Upon startup, the loading screen will begin to display all the Encoder Launch graphics rendered on the OLED display using the OLED.h library.
3. Start the game by selecting either BTN1 or BTN2 on the PIC's basic I/O shield.
4. Launch projectiles strategically to hit targets and gain points.
5. Enjoy the immersive sound effects as you play!
Credits
* Samuel Si, scsi@ucsc.edu
* Christian Hernandez, chruhern@ucsc.edu
* Haley Peczon, hpeczon@ucsc.edu