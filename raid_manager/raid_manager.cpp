// raid_manager.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
#include <Windows.h>
#include <string>

using namespace std;

int main()
{
    setlocale(NULL, "Russian");
    
    HANDLE hStart = CreateEvent(NULL, TRUE, FALSE, L"Local\\RaidStart");
    HANDLE hPause = CreateEvent(NULL, TRUE, FALSE, L"Local\\RaidPause");
    HANDLE hStop = CreateEvent(NULL, TRUE, FALSE, L"Local\\RaidStop");

    STARTUPINFO si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    wchar_t cmd [] = L"server.exe";

    if (!CreateProcess(NULL, cmd, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi))
    {
        cout << "Ошибка создания процесса" << endl;
        return GetLastError();
    }
    int choice;
    while (true)
    {
        system("cls");
        cout << "=== УПРАВЛЕНИЕ РЕЙДОМ ===" << endl;
        cout << "1. Старт рейда" << endl;
        cout << "2. Пауза рейда" << endl;
        cout << "3. Продолжить рейд" << endl;
        cout << "4. Стоп рейда (Завершить)" << endl;
        cout << "5. Выход" << endl;
        cout << ">>> ";
        cin >> choice;

        if (choice == 1) {
            SetEvent(hStart);
            cout << ">> Рейд начался" << endl;
        }
        else if (choice == 2) {
            SetEvent(hPause);
            cout << ">> Рейд на паузе" << endl;
        }
        else if (choice == 3) {
            ResetEvent(hPause);
            cout << ">> Рейд продолжается" << endl;
        }
        else if (choice == 4) {
            SetEvent(hStop);
            cout << ">> Рейд остановлен досрочно" << endl;
            break;
        }
        else if (choice == 5) {
            SetEvent(hStop);
            break;
        }
        Sleep(2000);
    }
    WaitForSingleObject(pi.hProcess, INFINITE);

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(hStart);
    CloseHandle(hPause);
    CloseHandle(hStop);

    return 0;
}

// Запуск программы: CTRL+F5 или меню "Отладка" > "Запуск без отладки"
// Отладка программы: F5 или меню "Отладка" > "Запустить отладку"

// Советы по началу работы 
//   1. В окне обозревателя решений можно добавлять файлы и управлять ими.
//   2. В окне Team Explorer можно подключиться к системе управления версиями.
//   3. В окне "Выходные данные" можно просматривать выходные данные сборки и другие сообщения.
//   4. В окне "Список ошибок" можно просматривать ошибки.
//   5. Последовательно выберите пункты меню "Проект" > "Добавить новый элемент", чтобы создать файлы кода, или "Проект" > "Добавить существующий элемент", чтобы добавить в проект существующие файлы кода.
//   6. Чтобы снова открыть этот проект позже, выберите пункты меню "Файл" > "Открыть" > "Проект" и выберите SLN-файл.
