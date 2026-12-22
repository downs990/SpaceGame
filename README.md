# Space Game

This is a game inspired by space invaders. Fully written in C++ , and is very much a work in progress. 

# Graphics Library 
It uses the <b>SFML</b> graphics library for the sprites and animation. 

All of the files for this library were manually copied into the root folder of this project. Therefore, you don't need to download from an external site. Just update your IDE path settings to get it to work.

See setup instructions below to get the library to work. 

# Screenshots
 -----------
<img width="45%" src="./assets/1.png"/>
<br/>
<img width="45%" src="./assets/2.png"/> 
<br/>
<img width="45%" src="./assets/3.png"/> 

<br/>

# Setup / Run
- Install Visual Studio 2022 
- Locate the Solution Explorer Window in the IDE
<br/><br/>
<img width="45%" src="./assets/4.png"/> 

<br/>

- Right click the project 4Sum
- Select Properties

<br/><br/>
<img width="45%" src="./assets/5.png"/> 

<br/> 

- Uppdate the setting "Additional Include Directories" to have the path to the SFML include directory.

<br/><br/>
<img src="./assets/6.png"/> 

- Select Apply
- Update the setting "Additional Library Directories" in the Linker tab
- Update this field to include the full path to the SFML lib directory


<br/>
<img src="./assets/7.png"/> 


<br/>

- Select Apply
- Select Okay
- Now you should be able to run the program using the green play button at the top of the IDE.