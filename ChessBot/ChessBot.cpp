#include <windows.h>
#include <iostream>
#include <cstdlib>
#include <vector>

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

int main()
{
    SetProcessDPIAware();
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
            SendMouse(MOUSEEVENTF_MOVE, x, y);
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