# OptiScan <img width="30" height="30" alt="Image" src="https://github.com/user-attachments/assets/b3c202ab-f5a6-41e3-adc2-8fa7c192c358" />

###### An open-source WiFi optimization and heatmap visualization tool  

[![Maintenance](https://img.shields.io/badge/Maintained%3F-yes-green.svg)](https://github.com/Temavrix/OptiScan) [![Documentation Status](https://readthedocs.org/projects/ansicolortags/badge/?version=latest)](https://github.com/Temavrix/OptiScan) [![contributions welcome](https://img.shields.io/badge/contributions-welcome-brightgreen.svg?style=flat)](https://github.com/Temavrix/OptiScan/issues)

Please consider donating some money to our organization to help fund this project:  
<a href="https://buymeacoffee.com/mahadhevha" target="_blank">
    <img src="https://www.buymeacoffee.com/assets/img/custom_images/orange_img.png" height="30"/>
</a>

<img width="200" alt="Image" src="https://github.com/user-attachments/assets/7ce16189-6957-4a43-88f5-f0a17998aff2" />



## Table Of Contents
- [What's New?](#whats-new)
- [Introducing OptiScan](#introducing-optiscan)
- [Running OptiScan On Your Computer](#running-optiscan-on-your-computer)
- [Optimized Modem Placement](#optimized-modem-placement)
- [Issues](#issues)
- [License](#license)



## What's New?
Here at Temavrix we are committed in keeping OptiScan up-to-date and up-to-speed with the growing tech solutions, services and algorithms. Hence this new commit includes:


```
OptiScan Changelogs:-

ANNOUNCEMENT:- 

1. Performance improvements and Optimizations

Code Checks Manifest:-
All Checks Status: ✅
-----------------------------------------
UX (User Experience) Checks: ✅
BackEnd Code-FrontEnd UI Integration Checks: ✅
(All evaluations are done by the R&D Department)

Last Updated: 08-July-2026 23:20 HRS (Singapore Standard Time)
Publisher: Temavrix
```
Keep up-to-date with what's happening on this repository by clicking the 'Star' and 'Watch' button on the top right corner of this repository.




## Introducing OptiScan
OptiScan is a real-time Wi-Fi visualization tool built with C++.

It monitors wireless signal strength (RSSI) and helps in Visualizing Wi-Fi coverage areas by using Color-coded signal strength mapping
and applying Gaussian smoothing for cleaner gradients.



## Running OptiScan On Your Computer
Clone Repository and Dear ImGui Repository:
```bash
>>> git clone https://github.com/yourusername/OptiScan.git
>>> cd OptiScan

>>> git submodule add https://github.com/ocornut/imgui dependencies/imgui
```
Build:
```bash
>>> cmake -B build -G "MinGW Makefiles"
>>> cmake -B build
>>> cmake --build build
```
Running:
```bash
>>> ./build/OptiScan.exe
```



## Optimized Modem Placement

By using weighted average formula we can calculate an approximate location of WiFi modem for optimal RSSI coverage throughout entire floor.

Weighted X
- x = (Σ wᵢxᵢ) / (Σ wᵢ)

Weighted Y
- y = (Σ wᵢyᵢ) / (Σ wᵢ)

Where:
- wᵢ = room weight
- xᵢ, yᵢ = room coordinates



## Issues
As this project is still in constant development, if you run into any issues while operating or have any suggestions or features, please feel free to drop by our [issues](https://github.com/Temavrix/OptiScan/issues) section and open a issue and we'll respond within 2-4 working days, Thank you for your understanding.


## License
IMPORTANT NOTE: Any User who are willing to Share or Re-Distribute OptiScan are kindly advised to:

1. A link to this repository from the user's 'Modified program' README file. 

This will be helpful for us as users will know it's original source and about our startup.
Please also refer to LICENSE file for clarifications.  
Thank you for your kind co-operation :-)


OptiScan Copyright (C) Temavrix 2026  
All Rights Reserved

Version 0.8