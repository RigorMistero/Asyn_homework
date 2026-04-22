#include <iostream>
#include <vector>
#include <future>
#include <thread>
#include <chrono>

void asyncFindMin(const std::vector<int>& arr, size_t start, size_t end, std::promise<size_t> prom) 
{
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    size_t minIndex = start;
    for (size_t i = start + 1; i < end; ++i) 
    {
        if (arr[i] < arr[minIndex]) 
        {
            minIndex = i;
        }
    }
    prom.set_value(minIndex);
}

void selectionSortAsync(std::vector<int>& arr) 
{
    const size_t n = arr.size();

    if (n <= 1) return;

    for (size_t i = 0; i < n - 1; ++i) 
    {
        std::cout << "Step " << i + 1 << ". Searching minimum in subarray [" << i << ".." << n - 1 << "]\n";

        std::promise<size_t> minPromise;
        std::future<size_t> minFuture = minPromise.get_future();

        std::thread searchThread(asyncFindMin, std::ref(arr), i, n, std::move(minPromise));

        size_t minIndex = minFuture.get();

        searchThread.join();

        if (minIndex != i) 
        {
            std::swap(arr[i], arr[minIndex]);
            std::cout << "  Changing arr[" << i << "]=" << arr[i]
                << " to arr[" << minIndex << "]=" << arr[minIndex] << "\n";
        }
        else 
        {
            std::cout << "  Element arr[" << i << "]=" << arr[i] << " at its place\n";
        }
    }
}

void selectionSortAsyncAlt(std::vector<int>& arr) 
{
    const size_t n = arr.size();

    if (n <= 1) return;

    for (size_t i = 0; i < n - 1; ++i) 
    {
        auto minFuture = std::async(std::launch::async, [&arr, i, n]() 
            {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            size_t minIndex = i;
            for (size_t j = i + 1; j < n; ++j) 
            {
                if (arr[j] < arr[minIndex]) 
                {
                    minIndex = j;
                }
            }
            return minIndex;
            });

        size_t minIndex = minFuture.get();

        if (minIndex != i) 
        {
            std::swap(arr[i], arr[minIndex]);
        }
    }
}

void printArray(const std::vector<int>& arr, const std::string& label) 
{
    std::cout << label << ": [";
    for (size_t i = 0; i < arr.size(); ++i) 
    {
        std::cout << arr[i];
        if (i < arr.size() - 1) std::cout << ", ";
    }
    std::cout << "]\n";
}

int main(int argc, char** argv) 
{
    std::vector<int> numbers = { 64, 25, 12, 22, 11, 36, 9, 81, 45 };
    printArray(numbers, "Original array");

    selectionSortAsync(numbers);

    printArray(numbers, "Sorted array ");

    std::cout << "\n--- Sort check ---\n";
    bool sorted = true;
    for (size_t i = 0; i < numbers.size() - 1; ++i) 
    {
        if (numbers[i] > numbers[i + 1]) 
        {
            sorted = false;
            break;
        }
    }
    std::cout << "Array sorted?: " << (sorted ? "Y" : "N") << "\n";

    std::cout << "\n=== Alternate version (std::async) ===\n";
    std::vector<int> numbers2 = { 42, 17, 89, 3, 56, 21, 74, 9 };
    printArray(numbers2, "Original array");
    selectionSortAsyncAlt(numbers2);
    printArray(numbers2, "Sorted array");

    return EXIT_SUCCESS;
}