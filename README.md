# OptiScan

###### A WiFi optimization and heatmap visualization tool  

[![Maintenance](https://img.shields.io/badge/Maintained%3F-yes-green.svg)](https://github.com/Temavrix/NexaView) [![Documentation Status](https://readthedocs.org/projects/ansicolortags/badge/?version=latest)](https://github.com/Temavrix/NexaView) [![contributions welcome](https://img.shields.io/badge/contributions-welcome-brightgreen.svg?style=flat)](https://github.com/Temavrix/NexaView/issues)

Please consider donating some money to our organization to help fund this project:  
<a href="https://buymeacoffee.com/mahadhevha" target="_blank">
    <img src="https://www.buymeacoffee.com/assets/img/custom_images/orange_img.png" height="30"/>
</a>


<img width="200" alt="Image" src="https://github.com/user-attachments/assets/407bb3c3-82a6-470a-88ab-b0192e5d23c1" />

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

By using weighted average formula.

### Weighted X

x = (Σ wᵢxᵢ) / (Σ wᵢ)

### Weighted Y

y = (Σ wᵢyᵢ) / (Σ wᵢ)

Where:

- wᵢ = room weight
- xᵢ, yᵢ = room coordinates

## Features RoadMap
* Multi-Network Scanning by detecting nearby Wi-Fi networks
* Historical session logging