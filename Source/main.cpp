
#include "Game.h"
#include "Platform/Windows/WindowsApplication.h"

#include <Windows.h>

int WINAPI wWinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ PWSTR pCmdLine,
    _In_ int nCmdShow
)
{
    WindowsApplication application("MassSnake");
    application.Run([] {
        Game game;
        game.Run();
    });
    return 0;
}