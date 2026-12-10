
#include "Game.h"
#include "Platform/Windows/WindowsApplication.h"

int WINAPI wWinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ PWSTR pCmdLine,
    _In_ int nCmdShow
)
{
    WindowsApplication application("MassSnake");
    Game game;
    game.Run();
    /*
    application.Run([] {
        Game game;
        game.Run();
    });*/
    return 0;
}