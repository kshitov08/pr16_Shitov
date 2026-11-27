// server.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
#include <Windows.h>
#include <string>
#include <cstdio>
#include <ctime>

using namespace std;

struct Bayum {
    long long health = 2200000;
    int resist = 44;
    int damage = 73843;
    int specialDamage = 150000;
    int attackCooldown = 5;
    int specialCooldown = 10;
};

struct Player {
    long long health = 500000;
    int damage = 12000;
    int specialDamage = 30000;
    int attackCooldown = 2;
    int specialCooldown = 5;
    int defense = 20;
    int dodgeChance = 15;
    char name[64];
    long long totalDamage = 0;
};

Bayum boss;
Player players[10];
int playerCount;
CRITICAL_SECTION cs;
bool gameOver = false;
DWORD startTime;
HANDLE hStart, hPause, hStop, hBossSpecial, hPlayerAttack[10];

void PrintAction(string name, string action)
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    cout << "[" << st.wHour << ":" << st.wMinute << ":" << st.wSecond << "] " << name << ": " << action << endl;
}

bool IsAnyPlayerAlive() {
    for (int i = 0; i < playerCount; i++) {
        if (players[i].health > 0) return true;
    }
    return false;
}

DWORD WINAPI BossThread(LPVOID param) {
    int basicT = 0, specialT = 0;
    WaitForSingleObject(hStart, INFINITE);

    while (!gameOver) {
        if (WaitForSingleObject(hStop, 0) == WAIT_OBJECT_0) { gameOver = true; break; }
        if (WaitForSingleObject(hPause, 0) == WAIT_OBJECT_0) { Sleep(100); continue; }

        Sleep(1000); basicT++; specialT++;

        if (basicT >= boss.attackCooldown) {
            basicT = 0;
            EnterCriticalSection(&cs);
            if (IsAnyPlayerAlive()) {
                int targetPlayer;
                do { targetPlayer = rand() % playerCount; } while (players[targetPlayer].health <= 0);
                PrintAction("Босс", "Направляет обычную атаку на " + string(players[targetPlayer].name));
                SetEvent(hPlayerAttack[targetPlayer]);
            }
            LeaveCriticalSection(&cs);
        }

        if (specialT >= boss.specialCooldown) {
            specialT = 0;
            EnterCriticalSection(&cs);
            if (IsAnyPlayerAlive()) {
                PrintAction("Босс", "СПЕЦИАЛЬНАЯ АТАКА (по всем)!");
                SetEvent(hBossSpecial);
            }
            LeaveCriticalSection(&cs);
        }
    }
    return 0;
}

DWORD WINAPI PlayerThread(LPVOID lpParam) {
    int id = (int)lpParam;
    int basicT = 0, specialT = 0;
    WaitForSingleObject(hStart, INFINITE);

    while (!gameOver) {
        if (WaitForSingleObject(hStop, 0) == WAIT_OBJECT_0) { gameOver = true; break; }
        if (WaitForSingleObject(hPause, 0) == WAIT_OBJECT_0) { Sleep(100); continue; }
        if (players[id].health <= 0) { Sleep(100); continue; }

        if (WaitForSingleObject(hPlayerAttack[id], 0) == WAIT_OBJECT_0) {
            EnterCriticalSection(&cs);
            if (rand() % 100 >= players[id].dodgeChance) {
                long long dmg = boss.damage * (100 - players[id].defense) / 100;
                players[id].health -= dmg;
                PrintAction(players[id].name, "Получил урон " + to_string(dmg));
                if (players[id].health <= 0) {
                    PrintAction(players[id].name, "ПОГИБ!");
                    if (!IsAnyPlayerAlive()) gameOver = true;
                }
            }
            else PrintAction(players[id].name, "Уклонился от атаки");
            LeaveCriticalSection(&cs);
        }

        if (WaitForSingleObject(hBossSpecial, 0) == WAIT_OBJECT_0) {
            EnterCriticalSection(&cs);
            int alive = 0; for (int i = 0; i < playerCount; i++) if (players[i].health > 0) alive++;
            double mod = (alive > 1) ? (1.0 - 0.05 * (alive - 1)) : 1.0;

            if (rand() % 100 >= players[id].dodgeChance) {
                long long dmg = (boss.specialDamage * mod) * (100 - players[id].defense) / 100;
                players[id].health -= dmg;
                PrintAction(players[id].name, "Получил урон " + to_string(dmg));
                if (players[id].health <= 0) {
                    PrintAction(players[id].name, "ПОГИБ!");
                    if (!IsAnyPlayerAlive()) gameOver = true;
                }
            }
            else PrintAction(players[id].name, "Уклонился от атаки");
            LeaveCriticalSection(&cs);
        }

        Sleep(1000); basicT++; specialT++;

        if (basicT >= players[id].attackCooldown) {
            basicT = 0;
            EnterCriticalSection(&cs);
            if (boss.health > 0 && !gameOver) {
                long long dmg = players[id].damage * (100 - boss.resist) / 100;
                boss.health -= dmg; players[id].totalDamage += dmg;
                PrintAction(players[id].name, "Атакует босса на " + to_string(dmg));
                if (boss.health <= 0) {
                    boss.health = 0;
                    PrintAction("Босс", "ПОВЕРЖЕН!");
                    gameOver = true;
                }
            }
            LeaveCriticalSection(&cs);
        }

        if (specialT >= players[id].specialCooldown) {
            specialT = 0;
            EnterCriticalSection(&cs);
            if (boss.health > 0 && !gameOver) {
                long long dmg = players[id].specialDamage * (100 - boss.resist) / 100;
                boss.health -= dmg; players[id].totalDamage += dmg;
                PrintAction(players[id].name, "Спец. атака на " + to_string(dmg));
                if (boss.health <= 0) {
                    boss.health = 0;
                    PrintAction("Босс", "ПОВЕРЖЕН!");
                    gameOver = true;
                }
            }
            LeaveCriticalSection(&cs);
        }
    }
    return 0;
}

int main() {
    setlocale(LC_ALL, "Russian");
    srand(time(0));

    do {
        cout << "Введите количество игроков в рейде (1-10): ";
        cin >> playerCount;
    } while (playerCount < 1 || playerCount > 10);

    for (int i = 0; i < playerCount; i++) {
        sprintf_s(players[i].name, "Игрок %d", i + 1);
    }

    hStart = OpenEvent(EVENT_ALL_ACCESS, FALSE, L"Local\\RaidStart");
    hPause = OpenEvent(EVENT_ALL_ACCESS, FALSE, L"Local\\RaidPause");
    hStop = OpenEvent(EVENT_ALL_ACCESS, FALSE, L"Local\\RaidStop");

    hBossSpecial = CreateEvent(NULL, TRUE, FALSE, NULL);
    for (int i = 0; i < playerCount; i++) hPlayerAttack[i] = CreateEvent(NULL, FALSE, FALSE, NULL);

    InitializeCriticalSection(&cs);
    startTime = GetTickCount();

    HANDLE hBoss = CreateThread(NULL, 0, BossThread, NULL, 0, NULL);
    HANDLE hPlayers[10];
    for (int i = 0; i < playerCount; i++) hPlayers[i] = CreateThread(NULL, 0, PlayerThread, (LPVOID)i, 0, NULL);

    WaitForSingleObject(hBoss, INFINITE);
    for (int i = 0; i < playerCount; i++) WaitForSingleObject(hPlayers[i], INFINITE);

    DWORD endTime = GetTickCount();

    cout << "\n=== БОЙ ЗАВЕРШЕН ===\n";
    if (boss.health <= 0) cout << "Победили ИГРОКИ! (Босс мертв)\n";
    else if (!IsAnyPlayerAlive()) cout << "Победил БОСС! (Все игроки мертвы)\n";
    else cout << "Бой прерван досрочно.\n";

    cout << "Длительность боя: " << (endTime - startTime) / 1000 << " сек.\n\n";

    for (int i = 0; i < playerCount - 1; i++) {
        for (int j = 0; j < playerCount - i - 1; j++) {
            if (players[j].totalDamage < players[j + 1].totalDamage) {
                Player temp = players[j];
                players[j] = players[j + 1];
                players[j + 1] = temp;
            }
        }
    }

    cout << "Топ-3 по нанесенному урону:\n";
    int topCount = (playerCount < 3) ? playerCount : 3;
    for (int i = 0; i < topCount; i++) {
        cout << players[i].name << ": " << players[i].totalDamage << "\n";
    }

    DeleteCriticalSection(&cs);
    system("pause");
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
