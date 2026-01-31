// zad11-sis.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <windows.h>
#include <iostream>
#include <conio.h>

#define MAX_LOGS 1000
#define MAX_TEXT 128

struct LogRecord {
    DWORD threadId;
    int priority;
    DWORD tick;
    char message[MAX_TEXT];
};

struct LogBuffer {
    LogRecord records[MAX_LOGS];
    volatile LONG index;
};

LogBuffer g_logBuffer = { 0 };
CRITICAL_SECTION g_cs;

void intToString(char* buf, int num) {
    if (num == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }
    int sign = 0;
    if (num < 0) {
        sign = 1;
        num = -num;
    }
    char temp[16];
    int i = 0;
    while (num > 0) {
        temp[i++] = '0' + (num % 10);
        num /= 10;
    }
    int j = 0;
    if (sign == 1) {
        buf[j++] = '-';
    }
    for (int k = i - 1; k >= 0; --k) {
        buf[j++] = temp[k];
    }
    buf[j] = '\0';
}

DWORD WINAPI LoggerThreadProc(LPVOID lpParam) {
    srand(GetTickCount64());
    int priority = *(int*)lpParam;
    SetThreadPriority(GetCurrentThread(), priority);

    for (int i = 0; i < 100; ++i) {

        EnterCriticalSection(&g_cs);

        LONG idx = g_logBuffer.index;
        if (idx < MAX_LOGS) {
            LogRecord* rec = &g_logBuffer.records[idx];
            rec->threadId = GetCurrentThreadId();
            rec->priority = priority;
            rec->tick = GetTickCount();
            char* msg = rec->message;
            char* p = msg;
            const char prefix[] = "Запись от потока ";
            int k = 0;
            while (prefix[k] != '\0') {
                *p++ = prefix[k++];
            }
            DWORD tid = rec->threadId;
            if (tid == 0) {
                *p++ = '0';
            }
            else {
                char numBuf[16];
                int n = 0;
                DWORD tmp = tid;
                while (tmp) {
                    numBuf[n++] = '0' + (tmp % 10);
                    tmp /= 10;
                }
                for (int a = n - 1; a >= 0; --a) {
                    *p++ = numBuf[a];
                }
            }
            const char mid[] = ", приоритет ";
            k = 0;
            while (mid[k] != '\0') {
                *p++ = mid[k++];
            }
            char prBuf[16];
            intToString(prBuf, rec->priority);
            k = 0;
            while (prBuf[k] != '\0') {
                *p++ = prBuf[k++];
            }
            const char end[] = ", тик ";
            k = 0;
            while (end[k] != '\0') {
                *p++ = end[k++];
            }
            DWORD tk = rec->tick;
            if (tk == 0) {
                *p++ = '0';
            }
            else {
                char tBuf[16];
                int n = 0;
                DWORD tmp = tk;
                while (tmp) {
                    tBuf[n++] = '0' + (tmp % 10);
                    tmp /= 10;
                }
                for (int a = n - 1; a >= 0; --a) {
                    *p++ = tBuf[a];
                }
            }
            *p = '\0';
            InterlockedIncrement(&g_logBuffer.index);
        }

        LeaveCriticalSection(&g_cs);

        Sleep(10 + (rand() % 91));
    }

    return 0;
}

DWORD WINAPI MonitorThreadProc(LPVOID lpParam) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);

    for (int cycle = 0; cycle < 200; ++cycle) {

        EnterCriticalSection(&g_cs);

        LONG current = g_logBuffer.index;
        LONG start = (current > 5) ? current - 5 : 0;
        std::cout << "\n--- Последние пять записей ---\n";
        for (LONG i = start; i < current; ++i) {
            std::cout << "[" << i << "] Поток " << g_logBuffer.records[i].threadId
                << " | Приоритет " << g_logBuffer.records[i].priority
                << " | Тик " << g_logBuffer.records[i].tick
                << " | " << g_logBuffer.records[i].message << "\n";
        }

        LeaveCriticalSection(&g_cs);

        Sleep(100);
    }
    return 0;
}

int main() {
    setlocale(0, "rus");

    InitializeCriticalSection(&g_cs);

    int prio1 = THREAD_PRIORITY_HIGHEST;
    int prio2 = THREAD_PRIORITY_NORMAL;
    int prio3 = THREAD_PRIORITY_BELOW_NORMAL;
    int prio4 = THREAD_PRIORITY_LOWEST;
    HANDLE threads[4];
    threads[0] = CreateThread(NULL, 0, LoggerThreadProc, &prio1, 0, NULL);
    threads[1] = CreateThread(NULL, 0, LoggerThreadProc, &prio2, 0, NULL);
    threads[2] = CreateThread(NULL, 0, LoggerThreadProc, &prio3, 0, NULL);
    threads[3] = CreateThread(NULL, 0, MonitorThreadProc, &prio4, 0, NULL);

    WaitForMultipleObjects(4, threads, TRUE, INFINITE);

    DeleteCriticalSection(&g_cs);

    for (int i = 0; i < 4; ++i) {
        CloseHandle(threads[i]);
    }
    std::cout << "\nРабота завершена.\n";
    _getch();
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
