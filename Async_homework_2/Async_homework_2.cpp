#include <iostream>
#include <vector>
#include <future>
#include <thread>
#include <algorithm>
#include <chrono>
#include <numeric>

template<typename Iterator, typename Function>
void parallelForEach(Iterator first, Iterator last, Function func,
    size_t minBlockSize = 1000) 
{
    size_t distance = std::distance(first, last);

    // Base case: small block - process sequentially
    if (distance <= minBlockSize) 
    {
        std::for_each(first, last, func);
        return;
    }

    // Split range in half
    Iterator middle = first;
    std::advance(middle, distance / 2);

    // Left half in async task
    auto future = std::async(std::launch::async,
        [first, middle, func, minBlockSize]() 
        {
            parallelForEach(first, middle, func, minBlockSize);
        });

    // Right half in current thread
    parallelForEach(middle, last, func, minBlockSize);

    // Wait for completion
    future.get();
}


void printVector(const std::vector<int>& vec, const std::string& label) 
{
    std::cout << label << ": [";
    for (size_t i = 0; i < vec.size(); ++i) 
    {
        std::cout << vec[i];
        if (i < vec.size() - 1) std::cout << ", ";
    }
    std::cout << "]\n";
}

double measureTime(std::function<void()> func) 
{
    auto start = std::chrono::high_resolution_clock::now();
    func();
    auto end = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double, std::milli>(end - start).count();
}

int main(int argc, char** argv) 
{
    std::cout << "=== PARALLEL FOR_EACH ===\n";
    std::cout << "Hardware threads: " << std::thread::hardware_concurrency() << "\n\n";

    // Demo 1: Small array
    std::cout << "--- Demo 1: Small array ---\n";
    std::vector<int> small = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
    printVector(small, "Before");

    parallelForEach(small.begin(), small.end(), [](int& x) { x *= 2; }, 2);

    printVector(small, "After (x2)");

    // Demo 2: Large array with performance comparison
    std::cout << "\n--- Demo 2: Performance comparison ---\n";

    const size_t N = 5000000; // 5 million
    std::vector<int> data1(N);
    std::vector<int> data2(N);
    std::iota(data1.begin(), data1.end(), 1);
    std::iota(data2.begin(), data2.end(), 1);

    // Sequential
    double seqTime = measureTime([&]() 
        {
        std::for_each(data1.begin(), data1.end(), [](int& x) { x = x * 2 + 1; });
        });

    // Parallel
    double parTime = measureTime([&]() 
        {
        parallelForEach(data2.begin(), data2.end(), [](int& x) { x = x * 2 + 1; }, 10000);
        });

    std::cout << "Array size: " << N << "\n";
    std::cout << "Sequential: " << seqTime << " ms\n";
    std::cout << "Parallel:   " << parTime << " ms\n";
    std::cout << "Speedup:    " << seqTime / parTime << "x\n";

    // Verify results
    bool match = std::equal(data1.begin(), data1.end(), data2.begin());
    std::cout << "Results match: " << (match ? "YES" : "NO") << "\n";

    // Demo 3: User input
    std::cout << "\n--- Demo 3: User input ---\n";

    size_t size;
    std::cout << "Enter array size: ";
    std::cin >> size;

    std::vector<int> userData(size);
    std::iota(userData.begin(), userData.end(), 1);

    std::cout << "Choose operation:\n";
    std::cout << "  1. Multiply by 2\n";
    std::cout << "  2. Square\n";
    std::cout << "Choice: ";

    int choice;
    std::cin >> choice;

    auto start = std::chrono::high_resolution_clock::now();

    if (choice == 1) 
    {
        parallelForEach(userData.begin(), userData.end(),
            [](int& x) { x *= 2; }, std::max(size / 100, size_t(100)));
    }
    else 
    {
        parallelForEach(userData.begin(), userData.end(),
            [](int& x) { x = x * x; }, std::max(size / 100, size_t(100)));
    }

    auto end = std::chrono::high_resolution_clock::now();
    double timeMs = std::chrono::duration<double, std::milli>(end - start).count();

    if (size <= 20) 
    {
        printVector(userData, "Result");
    }
    else 
    {
        std::cout << "First 10 elements: [";
        for (size_t i = 0; i < 10; ++i) 
        {
            std::cout << userData[i] << ", ";
        }
        std::cout << "...]\n";
    }

    std::cout << "Time: " << timeMs << " ms\n";

    return EXIT_SUCCESS;
}