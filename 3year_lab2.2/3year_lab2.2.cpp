#include <windows.h>
#include <iostream>
#include <time.h>

const int n = 3;
const int m = 4;
double matrix[n][m];
double total_sum = 0.0;

CRITICAL_SECTION cs_sum;
CRITICAL_SECTION cs_console;
HANDLE hSumThreads[n];
HANDLE hGenThreads[n];

struct RowData {
    int rowIndex;
};

DWORD WINAPI sumRow(LPVOID param) {
    RowData* data = (RowData*)param;
    int r = data->rowIndex;
    DWORD threadId = GetCurrentThreadId();

    double local_sum = 0.0;
    for (int j = 0; j < m; j++) {
        local_sum += matrix[r][j];

        EnterCriticalSection(&cs_console);
        std::cout << "[Сумматор ID: " << threadId << " | Строка: " << r
            << "] Шаг: прибавлен элемент [" << r << "][" << j << "] = "
            << matrix[r][j] << ". Сумма строки: " << local_sum << std::endl;
        LeaveCriticalSection(&cs_console);
    }

    EnterCriticalSection(&cs_sum);
    total_sum += local_sum;

    EnterCriticalSection(&cs_console);
    std::cout << "[Сумматор ID: " << threadId << " | Строка: " << r
        << "] Шаг: обновление общей суммы. Текущий итог: " << total_sum << std::endl;
    LeaveCriticalSection(&cs_console);
    LeaveCriticalSection(&cs_sum);

    return 0;
}

DWORD WINAPI generateRow(LPVOID param) {
    RowData* data = (RowData*)param;
    int r = data->rowIndex;
    DWORD threadId = GetCurrentThreadId();


    srand((unsigned int)time(NULL) ^ threadId);

    for (int j = 0; j < m; j++) {

        matrix[r][j] = ((double)rand() / RAND_MAX) * 200.0 - 100.0;

        EnterCriticalSection(&cs_console);
        std::cout << "[Генератор ID: " << threadId << " | Строка: " << r
            << "] Шаг: сгенерирован элемент [" << r << "][" << j << "] = "
            << matrix[r][j] << std::endl;
        LeaveCriticalSection(&cs_console);
    }

    EnterCriticalSection(&cs_console);
    std::cout << "[Генератор ID: " << threadId << " | Строка: " << r
        << "] Шаг: пробуждение сумматора." << std::endl;
    LeaveCriticalSection(&cs_console);

    ResumeThread(hSumThreads[r]);
    return 0;
}

int main() {
    setlocale(LC_ALL, "Russian");

    InitializeCriticalSection(&cs_sum);
    InitializeCriticalSection(&cs_console);

    RowData rData[n];

    std::cout << "Старт вычислений\n";

    for (int i = 0; i < n; i++) {
        rData[i].rowIndex = i;
        hSumThreads[i] = CreateThread(NULL, 0, sumRow, &rData[i], CREATE_SUSPENDED, NULL);
    }

    for (int i = 0; i < n; i++) {
        hGenThreads[i] = CreateThread(NULL, 0, generateRow, &rData[i], 0, NULL);
    }

    WaitForMultipleObjects(n, hGenThreads, TRUE, INFINITE);
    WaitForMultipleObjects(n, hSumThreads, TRUE, INFINITE);

    std::cout << "Финальный результат\n";
    std::cout << "Общая сумма элементов матрицы: " << total_sum << std::endl;

    for (int i = 0; i < n; i++) {
        CloseHandle(hGenThreads[i]);
        CloseHandle(hSumThreads[i]);
    }

    DeleteCriticalSection(&cs_sum);
    DeleteCriticalSection(&cs_console);

    return 0;
}