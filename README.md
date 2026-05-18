# OptiScan

## Introducing OptiScan
OptiScan is a real-time Wi-Fi visualization tool built with C++.

It monitors wireless signal strength (RSSI) and helps in Visualizing Wi-Fi coverage areas by using Color-coded signal strength mapping
and applying Gaussian smoothing for cleaner gradients.


## Running OptiScan On Your Computer
Clone Repository
```bash
git clone https://github.com/yourusername/OptiScan.git
cd OptiScan
```
Build
```bash
cmake -B build
cmake --build build
```
Running
```bash
./build/OptiScan.exe
```


## Features RoadMap
* Interactive Dashboard using Dear ImGui
* Multi-Network Scanning by detecting nearby Wi-Fi networks
* Historical session logging
