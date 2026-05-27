#include <iostream>  //Used for console output.
#include <windows.h> //Imports core Windows API definitions.
#include <wlanapi.h> //Imports the Native Wi-Fi API.
#include <opencv2/opencv.hpp>
#include <thread>
#include <string>
#include <fstream>
#include <vector>
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "misc/cpp/imgui_stdlib.h"
#include <GLFW/glfw3.h>
#include <atomic>
#include <mutex>
#include <chrono>
#include <cmath>
#include <algorithm>

//linking Windows libraries.
#pragma comment(lib,"wlanapi.lib") //Contains Wi-Fi API implementations
#pragma comment(lib,"ole32.lib") //Required internally by WLAN API
std::string input;
using namespace std;
static std::string terminalText;
static bool scrollToBottom = false;

std::vector<float> g_rssiSpectrum(512, -90.0f);

std::mutex g_rssiMutex;

std::atomic<bool> g_running = true;

struct RoomData {
    std::string room;
    int rssi;
    int status;
};

struct Cell {
    int id;
    int rssi;
    bool active;
};

static std::vector<float> spectrum(512);

// ----------------------------------------------------
// Generate fake RF spectrum
// Replace this later with FFT data
// ----------------------------------------------------
void UpdateSpectrum(float time)
{
    for (int i = 0; i < spectrum.size(); i++)
    {
        float x = (float)i / spectrum.size();

        // Base noise floor
        float value = 5.0f + (rand() % 15);

        // Large signal groups
        value += 70.0f * expf(-powf(x - 0.15f, 2) * 250.0f);
        value += 90.0f * expf(-powf(x - 0.50f, 2) * 120.0f);
        value += 75.0f * expf(-powf(x - 0.75f, 2) * 180.0f);

        // Spikes
        value += 40.0f * fabs(sinf(x * 100 + time * 4));
        value += 20.0f * fabs(cosf(x * 70 - time * 2));

        // Random peaks
        if (rand() % 30 == 0)
            value += 50;

        spectrum[i] = std::clamp(value, 0.0f, 100.0f);
    }
}

// ----------------------------------------------------
// Draw SDR-style spectrum
// ----------------------------------------------------
void DrawRSSIGraph(ImVec2 size)
{
    ImDrawList* draw = ImGui::GetWindowDrawList();

    ImVec2 pos = ImGui::GetCursorScreenPos();

    float width  = size.x;
    float height = size.y;

    // Background
    draw->AddRectFilled(
        pos,
        ImVec2(pos.x + width, pos.y + height),
        IM_COL32(5, 8, 15, 255)
    );

    // Grid
    for (int x = 0; x <= 10; x++)
    {
        float xx = pos.x + (width / 10.0f) * x;

        draw->AddLine(
            ImVec2(xx, pos.y),
            ImVec2(xx, pos.y + height),
            IM_COL32(40, 60, 90, 120)
        );
    }

    for (int y = 0; y <= 8; y++)
    {
        float yy = pos.y + (height / 8.0f) * y;

        draw->AddLine(
            ImVec2(pos.x, yy),
            ImVec2(pos.x + width, yy),
            IM_COL32(40, 60, 90, 120)
        );
    }

    std::vector<float> localData;

    {
        std::lock_guard<std::mutex> lock(g_rssiMutex);
        localData = g_rssiSpectrum;
    }

    for (int i = 0; i < localData.size() - 1; i++)
    {
        float rssi1 = localData[i];
        float rssi2 = localData[i + 1];

        // Convert RSSI (-100 to -30) to normalized height
        float norm1 = (rssi1 + 100.0f) / 70.0f;
        float norm2 = (rssi2 + 100.0f) / 70.0f;

        norm1 = std::clamp(norm1, 0.0f, 1.0f);
        norm2 = std::clamp(norm2, 0.0f, 1.0f);

        float x1 = pos.x + ((float)i / localData.size()) * width;
        float x2 = pos.x + ((float)(i + 1) / localData.size()) * width;

        float y1 = pos.y + height - norm1 * height;
        float y2 = pos.y + height - norm2 * height;

        // Red/yellow fill
        draw->AddRectFilledMultiColor(
            ImVec2(x1, y1),
            ImVec2(x2, pos.y + height),
            IM_COL32(255, 0, 0, 180),
            IM_COL32(255, 120, 0, 180),
            IM_COL32(0, 255, 0, 0),
            IM_COL32(0, 255, 0, 0)
        );

        // Green spectrum line
        draw->AddLine(
            ImVec2(x1, y1),
            ImVec2(x2, y2),
            IM_COL32(0, 255, 0, 255),
            2.0f
        );
    }

    // Border
    draw->AddRect(
        pos,
        ImVec2(pos.x + width, pos.y + height),
        IM_COL32(100, 150, 255, 100)
    );

    ImGui::Dummy(size);
}

void PrintToTerminal(const std::string& msg)
{
    terminalText += msg + "\n";
    scrollToBottom = true;
}

GLuint matToTexture(const cv::Mat& mat)
{
    cv::Mat rgbImage;
    cv::cvtColor(mat, rgbImage, cv::COLOR_BGR2RGB);

    GLuint textureID;
    glGenTextures(1, &textureID);

    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGB,
        rgbImage.cols,
        rgbImage.rows,
        0,
        GL_RGB,
        GL_UNSIGNED_BYTE,
        rgbImage.data
    );

    glBindTexture(GL_TEXTURE_2D, 0);

    return textureID;
}

GLuint mapping(){
    const int ROWS = 5;
    const int COLS = 7;
    const int SCALE = 100;

    std::vector<std::vector<Cell>> grid(ROWS, std::vector<Cell>(COLS));
    int counter = 1;

    for(int i = 0; i < ROWS; i++) {
        for(int j = 0; j < COLS; j++) {
            grid[i][j] = {counter++, -100, false};
        }
    }

    // RSSI values
    std::ifstream file("rssi.txt");
    std::vector<RoomData> rooms;
    RoomData temp;

    int roomtest;
    int rssitest;
    int statustest;

    while (file >> roomtest >> rssitest >> statustest) {
        int a = (roomtest - 1) / COLS;
        int b = (roomtest - 1) % COLS;
        if (a >= 0 && a < ROWS && b >= 0 && b < COLS)
        {
            grid[a][b] = {roomtest, rssitest, true};
        }
    }

    file.close();

    // Create low-resolution heat matrix
    cv::Mat heat(ROWS, COLS, CV_8UC1, cv::Scalar(0));
    cv::Mat mask(ROWS, COLS, CV_8UC1, cv::Scalar(0));

    for(int i = 0; i < ROWS; i++) {
        for(int j = 0; j < COLS; j++) {
            if(grid[i][j].active) {
                int rssi = grid[i][j].rssi;
                int intensity = std::clamp((rssi + 100) * 255 / 70,0,255);

                heat.at<uchar>(i, j) = intensity;
                // Active measurement
                mask.at<uchar>(i, j) = 255;
            }
        }
    }

    // Upscale
    cv::Mat heatLarge;
    cv::Mat maskLarge;

    cv::resize(heat,heatLarge,cv::Size(COLS * SCALE, ROWS * SCALE),0,0,cv::INTER_CUBIC);
    cv::resize(mask,maskLarge,cv::Size(COLS * SCALE, ROWS * SCALE),0,0,cv::INTER_CUBIC);

    // Smooth both
    cv::GaussianBlur(heatLarge,heatLarge,cv::Size(0,0),35);
    cv::GaussianBlur(maskLarge,maskLarge,cv::Size(0,0),45);

    // Apply heat colors
    cv::Mat colored;
    cv::applyColorMap(heatLarge,colored,cv::COLORMAP_TURBO);

    // Blend with Black  background
    cv::Mat finalImage(colored.size(), CV_8UC3, cv::Scalar(0,0,0));

    // Optional: draw grid lines
    for(int i = 0; i <= ROWS; i++) {
        cv::line(
            colored,
            cv::Point(0, i * SCALE),
            cv::Point(COLS * SCALE, i * SCALE),
            cv::Scalar(255,255,255),
            1
        );
    }

    for(int j = 0; j <= COLS; j++) {
        cv::line(
            colored,
            cv::Point(j * SCALE, 0),
            cv::Point(j * SCALE, ROWS * SCALE),
            cv::Scalar(255,255,255),
            1
        );
    }


    for(int y = 0; y < colored.rows; y++) {
        for(int x = 0; x < colored.cols; x++) {
            float alpha = maskLarge.at<uchar>(y,x) / 255.0f;
            cv::Vec3b heatPixel =colored.at<cv::Vec3b>(y,x);
            cv::Vec3b blackPixel(0,0,0);
            cv::Vec3b result;

            for(int c = 0; c < 3; c++) {
                result[c] =
                    static_cast<uchar>(
                        blackPixel[c] * (1.0f - alpha) +
                        heatPixel[c] * alpha
                    );
            }

            finalImage.at<cv::Vec3b>(y,x) = result;
        }
    }

    GLuint texture = matToTexture(finalImage);
    return texture;
}

void predict(){
    const int ROWS = 5;
    const int COLS = 7;

    std::ifstream f("rssi.txt");

    int room;
    int rssi;
    int status;
    int weight;
    int wixi = 0;
    float finalx;
    int wiyi = 0;
    float finaly;
    int wi = 0;

    std::string getroom;
    while(f >> room >> rssi >> status){
        rssi = 100 + rssi;
        //std::cout << "room: " << room << " , rssi: " << rssi << std::endl;

        int x = (room - 1) % COLS;
        int y = (room - 1) / COLS;
        //std::cout << x << "," << y << std::endl;

        wixi = wixi + (rssi * x);
        wiyi = wiyi + (rssi * y); 
        wi = wi + rssi;
    }

    //std::cout << "wixi: " << wixi << " , wiyi: " << wiyi << std::endl;
    //std::cout << "wi: " << wi << std::endl;

    finalx = (float) wixi / wi;
    finaly = (float) wiyi / wi;
    int bestX = round(finalx);
    int bestY = round(finaly);

    //std::cout << "room: " << bestX << " , room: " << bestY << std::endl;

    int bestRoom = bestY * COLS + bestX + 1;

    PrintToTerminal("Suggested room to place Modem: " + std::to_string(bestRoom));
    
    f.close();
}


void scan(std::string pos){
    HANDLE hClient = NULL; //reference/pointer to a Windows resource to store the Wi-Fi session handle
    DWORD dwVersion = 0; //Windows unsigned 32-bit integer type to stores WLAN API version
    DWORD dwResult = 0; //Stores success/error codes from API calls
    DWORD dwResultone = 0; 
    LONG* pRssi = NULL; //Stores RSSI value

    //connects your program to the Windows Wi-Fi service
    dwResult = WlanOpenHandle(2, NULL, &dwVersion, &hClient);

    //Checks if function failed
    if (dwResult != ERROR_SUCCESS){
        PrintToTerminal("Failed to open WLAN handle\n");
    }

    PWLAN_INTERFACE_INFO_LIST pIfList = NULL; //Will hold all Wi-Fi adapters/interfaces data

    //Asks Windows to give all Wi-Fi interfaces
    dwResult = WlanEnumInterfaces( hClient, NULL, &pIfList);

    //Error check again and ensures interface enumeration worked.
    if (dwResult != ERROR_SUCCESS){
        PrintToTerminal("Failed to enumerate interfaces\n");
        WlanCloseHandle(hClient,NULL); //Frees WLAN resources before exiting
    }

    //Loop through interfaces
    //Iterates through every Wi-Fi adapter.
    //pIfList->dwNumberOfItems is Structure member containing total interfaces.
    for (unsigned int i = 0; i < pIfList->dwNumberOfItems; i++) {

        //Gets current adapter information.
        PWLAN_INTERFACE_INFO pIfInfo = &pIfList->InterfaceInfo[i];

        //Will store current Wi-Fi connection details.
        WLAN_CONNECTION_ATTRIBUTES* pConnectInfo = NULL;
        DWORD dataSize = 0; //Stores returned data size.
        WLAN_OPCODE_VALUE_TYPE opCode; //Stores query result type.

        std::ifstream file("rssi.txt");

        for(int i=0 ; i<1 ; i++){
            //asks Windows to tell about the current Wi-Fi connection.
            dwResult = WlanQueryInterface(
                hClient,
                &pIfInfo->InterfaceGuid,
                wlan_intf_opcode_rssi,
                NULL,
                &dataSize,
                (PVOID*)&pRssi,
                &opCode
            );

            //asks windows to measure RSSI value
            dwResultone = WlanQueryInterface(
               hClient,
               &pIfInfo->InterfaceGuid,
               wlan_intf_opcode_current_connection,
               NULL,
               &dataSize,
               (PVOID*)&pConnectInfo,
               &opCode
            );

            //Check Query Success and Proceeds only if Wi-Fi query worked.
            if (dwResult == ERROR_SUCCESS  && dwResultone == ERROR_SUCCESS) {
                // Signal quality (0 - 100)
                //This extracts signal quality.
                //wlanAssociationAttributes Contains Wi-Fi connection details.
                ULONG signalQuality = pConnectInfo->wlanAssociationAttributes.wlanSignalQuality;
                PrintToTerminal("Measuring Iteration: " + std::to_string(i));
                //Print RSSI value
                PrintToTerminal("RSSI: " + std::to_string(*pRssi) + " dBm");
                //Print Signal Strength
                PrintToTerminal("Signal Strength: " + std::to_string(signalQuality) + "%");
                //Free Connection Memory
                WlanFreeMemory(pConnectInfo);
                bool roomFound = false;

                if (!file) {
                    PrintToTerminal("Failed to open file\n");
                }

                std::vector<RoomData> rooms;
                RoomData temp;

                // Read all data
                while (file >> temp.room >> temp.rssi >> temp.status) {
                    // Update matching room
                    if (temp.room == pos) {
                        temp.rssi = *pRssi;
                        roomFound = true;
                    }
                    rooms.push_back(temp);
                }

                std::ofstream outFile("rssi.txt");

                // Add new room if not found
                if (!roomFound) {
                    RoomData newRoom;
                    newRoom.room = pos;
                    newRoom.rssi = *pRssi;
                    newRoom.status = 1;
                    rooms.push_back(newRoom);
                    if (!outFile) {
                        PrintToTerminal("Failed to write file\n");
                    }
                    for (const auto& room : rooms) {
                        outFile << room.room << " "  << room.rssi << " " << room.status << "\n";
                    }
                }
                else {
                    if (!outFile) {
                        PrintToTerminal("Failed to write file\n");
                    }
                    for (const auto& room : rooms) {
                        outFile << room.room << " "  << room.rssi << " " << room.status << "\n";
                    }
                }
                outFile.close();
                PrintToTerminal("Room updated successfully\n");
            }
            //std::this_thread::sleep_for(5000ms);
        }
    }

    //Cleanup interface memory.
    if (pIfList != NULL)
        WlanFreeMemory(pIfList);
    //Ends WLAN session.
    WlanCloseHandle(hClient, NULL);

}

void RSSIWorker()
{

    while (g_running){

        HANDLE hClient = NULL; //reference/pointer to a Windows resource to store the Wi-Fi session handle
        DWORD dwVersion = 0; //Windows unsigned 32-bit integer type to stores WLAN API version
        DWORD dwResult = 0; //Stores success/error codes from API calls
        DWORD dwResultone = 0; 
        LONG* pRssi = NULL; //Stores RSSI value

        //connects your program to the Windows Wi-Fi service
        dwResult = WlanOpenHandle(2, NULL, &dwVersion, &hClient);

        //Checks if function failed
        if (dwResult != ERROR_SUCCESS){
            PrintToTerminal("Failed to open WLAN handle\n");
        }

        PWLAN_INTERFACE_INFO_LIST pIfList = NULL; //Will hold all Wi-Fi adapters/interfaces data

        //Asks Windows to give all Wi-Fi interfaces
        dwResult = WlanEnumInterfaces( hClient, NULL, &pIfList);

        //Error check again and ensures interface enumeration worked.
        if (dwResult != ERROR_SUCCESS){
            PrintToTerminal("Failed to enumerate interfaces\n");
            WlanCloseHandle(hClient,NULL); //Frees WLAN resources before exiting
        }

        //Loop through interfaces
        //Iterates through every Wi-Fi adapter.
        //pIfList->dwNumberOfItems is Structure member containing total interfaces.
        for (unsigned int i = 0; i < pIfList->dwNumberOfItems; i++) {

            //Gets current adapter information.
            PWLAN_INTERFACE_INFO pIfInfo = &pIfList->InterfaceInfo[i];

            //Will store current Wi-Fi connection details.
            WLAN_CONNECTION_ATTRIBUTES* pConnectInfo = NULL;
            DWORD dataSize = 0; //Stores returned data size.
            WLAN_OPCODE_VALUE_TYPE opCode; //Stores query result type.


            //asks Windows to tell about the current Wi-Fi connection.
            dwResult = WlanQueryInterface(
                hClient,
                &pIfInfo->InterfaceGuid,
                wlan_intf_opcode_rssi,
                NULL,
                &dataSize,
                (PVOID*)&pRssi,
                &opCode
            );

            //asks windows to measure RSSI value
            dwResultone = WlanQueryInterface(
            hClient,
            &pIfInfo->InterfaceGuid,
            wlan_intf_opcode_current_connection,
            NULL,
            &dataSize,
            (PVOID*)&pConnectInfo,
            &opCode
            );

            //Check Query Success and Proceeds only if Wi-Fi query worked.
            if (dwResult == ERROR_SUCCESS  && dwResultone == ERROR_SUCCESS) {
                // Signal quality (0 - 100)
                //This extracts signal quality.
                //wlanAssociationAttributes Contains Wi-Fi connection details.
                ULONG signalQuality = pConnectInfo->wlanAssociationAttributes.wlanSignalQuality;
                //Print RSSI value
                {
                    std::lock_guard<std::mutex> lock(g_rssiMutex);

                    // Scroll left
                    for (size_t i = 0; i < g_rssiSpectrum.size() - 1; i++)
                    {
                        g_rssiSpectrum[i] = g_rssiSpectrum[i + 1];
                    }

                    // Insert newest RSSI
                    g_rssiSpectrum.back() = (float)(*pRssi);
                }
                //Free Connection Memory
                WlanFreeMemory(pConnectInfo);
            }
        }

        //Cleanup interface memory.
        if (pIfList != NULL)
            WlanFreeMemory(pIfList);
        //Ends WLAN session.
        WlanCloseHandle(hClient, NULL);

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}



int main()
{
    // Initialize GLFW
    if (!glfwInit())
    {
        std::cout << "Failed to initialize GLFW\n";
        return -1;
    }

    // OpenGL version
    const char* glsl_version = "#version 130";

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    GLFWwindow* window = glfwCreateWindow( 1280, 720, "Optiscan", nullptr, nullptr);

    if (window == nullptr)
    {
        std::cout << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    // Setup ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    (void)io;

    ImGui::StyleColorsDark();

    // Start background thread
    std::thread rssiThread(RSSIWorker);

    // Initialize backends
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);
    bool heatmapNeedsUpdate = true;

    // Main loop
    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();
        static int number = 0;
        GLuint heatmapTexture;
        ImVec2 windowSize(320, 320);
        ImVec2 windowSizeone(320, 400);
        ImVec2 windowSizetwo(970, 720);
        float time = (float)ImGui::GetTime();

        // Start frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // UI
        // Window 1
        ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
        ImGui::SetNextWindowSize(windowSize, ImGuiCond_Always);
        ImGui::Begin("Floor Plan", nullptr, ImGuiWindowFlags_NoResize);
        ImGui::Text("Floor Plan: ");
        ImGui::Text("___________________________________________" );
        ImGui::Text("|  1  |  2  |  3  |  4  |  5  |  6  |  7  |" );
        ImGui::Text("-------------------------------------------" );
        ImGui::Text("|  8  |  9  |  10 |  11 |  12 |  13 |  14 |" );
        ImGui::Text("-------------------------------------------" );
        ImGui::Text("|  15 |  16 |  17 |  18 |  19 |  10 |  21 |" );
        ImGui::Text("-------------------------------------------" );
        ImGui::Text("|  22 |  23 |  24 |  25 |  26 |  27 |  28 |" );
        ImGui::Text("-------------------------------------------" );
        ImGui::Text("|  29 |  30 |  31 |  32 |  33 |  34 |  35 |" );
        ImGui::Text("-------------------------------------------" );
        ImGui::End();


        // Window 2
        ImGui::SetNextWindowPos(ImVec2(0, 320), ImGuiCond_Always);
        ImGui::SetNextWindowSize(windowSizeone, ImGuiCond_Always);
        ImGui::Begin("Settings", nullptr, ImGuiWindowFlags_NoResize);
        ImGui::Text("Choose room number");
        ImGui::InputInt("Number", &number);
        if (ImGui::Button("Scan Now")){
            if(number <= 35){
                scan(std::to_string(number));
                heatmapTexture = mapping();
            } else {
                PrintToTerminal("Choose below 36");
            }
        }

        if(ImGui::Button("Reset Recordings")){
            std::ofstream file("rssi.txt");
            file.close();
            heatmapTexture = mapping();
            heatmapNeedsUpdate = false;
        }

        ImGui::BeginChild("ScrollRegion", ImVec2(0, -30), true);
        ImGui::TextUnformatted(terminalText.c_str());
        if (scrollToBottom)
        {
            ImGui::SetScrollHereY(1.0f);
            scrollToBottom = false;
        }

        ImGui::EndChild();
        ImGui::End();


        // Window 3
        ImGui::SetNextWindowPos(ImVec2(320, 0), ImGuiCond_Always);
        ImGui::SetNextWindowSize(windowSizetwo, ImGuiCond_Always);
        ImGui::Begin("WiFi Heatmap", nullptr, ImGuiWindowFlags_NoResize);
        ImGui::Image(
            (ImTextureID)(intptr_t)heatmapTexture,
            ImVec2(900, 500)
        );
        
        if (heatmapNeedsUpdate) {
            heatmapTexture = mapping();
            heatmapNeedsUpdate = false;
        }
        if(ImGui::Button("Find Optimal Modem Placement")){
            predict();
        }
        UpdateSpectrum(ImGui::GetTime());
        DrawRSSIGraph(ImVec2(900, 150));
        ImGui::End();

        // Render
        ImGui::Render();

        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);

        glViewport(0, 0, display_w, display_h);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    // Stop worker thread
    g_running = false;

    if (rssiThread.joinable()){
        rssiThread.join();
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}