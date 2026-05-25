# OptiScan

<img height="150" alt="Image" src="https://github.com/user-attachments/assets/994e7a79-aced-438a-ae01-324099c11918" />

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


## Features RoadMap
* Finding Optimal location to place WiFi modem
* Multi-Network Scanning by detecting nearby Wi-Fi networks
* Historical session logging