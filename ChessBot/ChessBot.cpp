#include <windows.h>
#include <iostream>
#include <cstdlib>
#include <vector>
#include <cmath>
#include <random>

void SendMouse(DWORD flags, int x, int y)
{
    INPUT input = {};
    input.type = INPUT_MOUSE;
    input.mi.dx = x * 65535 / (GetSystemMetrics(SM_CXSCREEN) - 1);
    input.mi.dy = y * 65535 / (GetSystemMetrics(SM_CYSCREEN) - 1);
    input.mi.dwFlags = flags | MOUSEEVENTF_ABSOLUTE;
    SendInput(1, &input, sizeof(INPUT));
}

bool IsGreen(int red, int green, int blue)
{
    return std::abs(red - 63) <= 10
        && std::abs(green - 185) <= 10
        && std::abs(blue - 80) <= 10;
}

std::vector<RGBQUAD> TakeScreenshot(int width, int height)
{
    std::vector<RGBQUAD> pixels(width * height);
    HDC screen = GetDC(nullptr);
    HDC memory = CreateCompatibleDC(screen);
    HBITMAP bitmap = CreateCompatibleBitmap(screen, width, height);
    HGDIOBJ previous = SelectObject(memory, bitmap);
    BitBlt(memory, 0, 0, width, height, screen, 0, 0, SRCCOPY);
    SelectObject(memory, previous);

    BITMAPINFO info = {};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    GetDIBits(memory, bitmap, 0, height, pixels.data(), &info, DIB_RGB_COLORS);

    DeleteObject(bitmap);
    DeleteDC(memory);
    ReleaseDC(nullptr, screen);
    return pixels;
}

bool FindSquare(int& centreX, int& centreY)
{
    int width = GetSystemMetrics(SM_CXSCREEN);
    int height = GetSystemMetrics(SM_CYSCREEN);
    std::vector<RGBQUAD> pixels = TakeScreenshot(width, height);

    int left = width;
    int right = -1;
    int top = height;
    int bottom = -1;

    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            RGBQUAD pixel = pixels[y * width + x];
            if (!IsGreen(pixel.rgbRed, pixel.rgbGreen, pixel.rgbBlue)) continue;

            if (x < left) left = x;
            if (x > right) right = x;
            if (y < top) top = y;
            if (y > bottom) bottom = y;
        }
    }

    if (right == -1) return false;

    int boxWidth = right - left + 1;
    int boxHeight = bottom - top + 1;
    if (boxWidth < 30 || std::abs(boxWidth - boxHeight) > 6) return false;

    centreX = (left + right) / 2;
    centreY = (top + bottom) / 2;
    return true;
}

void Click(int x, int y)
{
    SendMouse(MOUSEEVENTF_LEFTDOWN, x, y);
    Sleep(30);
    SendMouse(MOUSEEVENTF_LEFTUP, x, y);
}

void Glide(int targetX, int targetY)
{
    POINT start;
    GetCursorPos(&start);
    const int steps = 30;

    for (int i = 1; i <= steps; i++)
    {
        double progress = (double)i / steps;
        int x = (int)std::lround(start.x + (targetX - start.x) * progress);
        int y = (int)std::lround(start.y + (targetY - start.y) * progress);
        SendMouse(MOUSEEVENTF_MOVE, x, y);
        Sleep(10);
    }
}

double RandomBetween(double low, double high)
{
    static std::mt19937 generator(std::random_device{}());
    return std::uniform_real_distribution<double>(low, high)(generator);
}

void WanderThenSnap(int targetX, int targetY)
{
    POINT start;
    GetCursorPos(&start);

    double angle = RandomBetween(0, 6.283);
    double radius = RandomBetween(70, 130);
    double endX = targetX + std::cos(angle) * radius;
    double endY = targetY + std::sin(angle) * radius;
    double bendX = (start.x + endX) / 2 + RandomBetween(-80, 80);
    double bendY = (start.y + endY) / 2 + RandomBetween(-80, 80);

    double distance = std::hypot(endX - start.x, endY - start.y);
    int steps = 20 + (int)(distance / 4);

    for (int i = 1; i <= steps; i++)
    {
        double t = (double)i / steps;
        t = t * t * (3 - 2 * t);
        double x = (1 - t) * (1 - t) * start.x + 2 * (1 - t) * t * bendX + t * t * endX;
        double y = (1 - t) * (1 - t) * start.y + 2 * (1 - t) * t * bendY + t * t * endY;
        SendMouse(MOUSEEVENTF_MOVE, (int)std::lround(x), (int)std::lround(y));
        Sleep(5);
    }

    Sleep((DWORD)RandomBetween(150, 600));
    SendMouse(MOUSEEVENTF_MOVE, targetX, targetY);
}

int main()
{
    SetProcessDPIAware();

    int mode = 0;
    std::cout << "1 = jump, 2 = glide, 3 = wander then snap: ";
    std::cin >> mode;

    if (mode < 1 || mode > 3)
    {
        std::cout << "Run it again and type 1, 2 or 3.\n";
        return 1;
    }

    std::cout << "Press Start on the page, then let go of the mouse.\n";
    std::cout << "Hold Esc to stop.\n";

    int clicks = 0;
    int misses = 0;

    while (!(GetAsyncKeyState(VK_ESCAPE) & 0x8000))
    {
        int x = 0;
        int y = 0;

        if (FindSquare(x, y))
        {
            misses = 0;
            Sleep(500);

            if (mode == 1) SendMouse(MOUSEEVENTF_MOVE, x, y);
            else if (mode == 2) Glide(x, y);
            else WanderThenSnap(x, y);

            Sleep(30);
            Click(x, y);
            clicks++;
            Sleep(200);
        }
        else
        {
            misses++;
            if (clicks > 0 && misses > 20) break;
            Sleep(100);
        }
    }

    std::cout << "Finished after " << clicks << " clicks.\n";
    return 0;
}