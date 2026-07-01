#include <SFML/Graphics.hpp>
#include <vector>
#include <algorithm>
#include <random>
#include <thread>
#include <chrono>
#include <string>
#include <iostream>

// Enums make state management highly readable
enum class AppMode { Menu, Sorting, Hanoi };
enum class SortAlgorithm { Bubble, Selection };

class AlgorithmVisualizer {
private:
    // Window and UI components
    sf::RenderWindow window;
    sf::Font font;
    int windowWidth = 1000;
    int windowHeight = 600;

    // Application State
    AppMode currentMode = AppMode::Menu;
    SortAlgorithm currentSort = SortAlgorithm::Bubble;
    int animationDelayMs = 10;
    
    // Sorting Data
    std::vector<int> sortArray;
    int arraySize = 50;
    bool isSorted = false;

    // Hanoi Data
    std::vector<int> pegs[3];
    std::vector<std::pair<int, int>> hanoiMoves;
    int discCount = 5;
    size_t currentMoveIndex = 0;
    std::chrono::steady_clock::time_point lastMoveTime;

public:
    // Fixed initialization: Hardcoded the window size directly to prevent memory order bugs
    AlgorithmVisualizer() : window(sf::VideoMode({1000, 600}), "SDE Master Project - OOP Edition") {
        window.setFramerateLimit(60);
        
        // Load default system font
        if (!font.openFromFile("C:/Windows/Fonts/arial.ttf")) {
            std::cerr << "Failed to load font! Check path.\n";
        }
    }

    void run() {
        while (window.isOpen()) {
            handleEvents();
            render();
        }
    }

private:
    void handleEvents() {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
            
            if (const auto* keyEvent = event->getIf<sf::Event::KeyPressed>()) {
                handleKeyPress(keyEvent->code);
            }
        }
    }

    void handleKeyPress(sf::Keyboard::Key key) {
        if (currentMode == AppMode::Menu) {
            switch (key) {
                case sf::Keyboard::Key::Num1: initializeSorting(); break;
                case sf::Keyboard::Key::Num2: initializeHanoi(); break;
                case sf::Keyboard::Key::Up:   animationDelayMs = std::max(0, animationDelayMs - 5); break;
                case sf::Keyboard::Key::Down: animationDelayMs += 5; break;
                case sf::Keyboard::Key::Right: arraySize += 10; discCount = std::min(12, discCount + 1); break;
                case sf::Keyboard::Key::Left:  arraySize = std::max(10, arraySize - 10); discCount = std::max(3, discCount - 1); break;
                case sf::Keyboard::Key::S:     currentSort = (currentSort == SortAlgorithm::Bubble) ? SortAlgorithm::Selection : SortAlgorithm::Bubble; break;
                default: break;
            }
        } else if (key == sf::Keyboard::Key::Escape) {
            currentMode = AppMode::Menu; // Instantly return to menu
        }
    }

    // --- Initialization Methods ---

    void initializeSorting() {
        sortArray.resize(arraySize);
        for (int i = 0; i < arraySize; ++i) sortArray[i] = i + 1;
        
        unsigned seed = std::chrono::system_clock::now().time_since_epoch().count();
        std::shuffle(sortArray.begin(), sortArray.end(), std::default_random_engine(seed));
        
        isSorted = false;
        currentMode = AppMode::Sorting;
    }

    void initializeHanoi() {
        for (int i = 0; i < 3; ++i) pegs[i].clear();
        hanoiMoves.clear();
        
        for (int i = discCount; i >= 1; --i) pegs[0].push_back(i);
        
        calculateHanoiMoves(discCount, 0, 1, 2);
        
        currentMoveIndex = 0;
        lastMoveTime = std::chrono::steady_clock::now();
        currentMode = AppMode::Hanoi;
    }

    void calculateHanoiMoves(int n, int fromPeg, int auxPeg, int toPeg) {
        if (n == 0) return;
        calculateHanoiMoves(n - 1, fromPeg, toPeg, auxPeg);
        hanoiMoves.push_back({fromPeg, toPeg});
        calculateHanoiMoves(n - 1, auxPeg, fromPeg, toPeg);
    }

    // --- Active Algorithm Execution ---

    bool pumpEventsDuringAlgorithm() {
        // Allows the user to close window or press ESC while algorithm is running
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                return false; 
            }
            if (const auto* keyEvent = event->getIf<sf::Event::KeyPressed>()) {
                if (keyEvent->code == sf::Keyboard::Key::Escape) {
                    currentMode = AppMode::Menu;
                    return false;
                }
            }
        }
        return true;
    }

    void runSortingAlgorithm() {
        if (isSorted) return;

        bool keepRunning = true;

        if (currentSort == SortAlgorithm::Bubble) {
            for (int i = 0; i < arraySize - 1 && keepRunning; ++i) {
                for (int j = 0; j < arraySize - i - 1 && keepRunning; ++j) {
                    keepRunning = pumpEventsDuringAlgorithm();
                    if (!keepRunning) break;

                    if (sortArray[j] > sortArray[j + 1]) {
                        std::swap(sortArray[j], sortArray[j + 1]);
                    }
                    renderSortingFrame(j, j + 1);
                    std::this_thread::sleep_for(std::chrono::milliseconds(animationDelayMs));
                }
            }
        } else { // Selection Sort
            for (int i = 0; i < arraySize - 1 && keepRunning; ++i) {
                int minIndex = i;
                for (int j = i + 1; j < arraySize && keepRunning; ++j) {
                    keepRunning = pumpEventsDuringAlgorithm();
                    if (!keepRunning) break;

                    if (sortArray[j] < sortArray[minIndex]) {
                        minIndex = j;
                    }
                    renderSortingFrame(j, minIndex, i);
                    std::this_thread::sleep_for(std::chrono::milliseconds(animationDelayMs));
                }
                if (keepRunning && minIndex != i) {
                    std::swap(sortArray[i], sortArray[minIndex]);
                }
            }
        }
        
        if (keepRunning) isSorted = true;
    }

    void updateHanoi() {
        auto now = std::chrono::steady_clock::now();
        int delayThreshold = animationDelayMs * 10; // Scale up delay for Hanoi visibility
        
        if (currentMoveIndex < hanoiMoves.size() && 
            std::chrono::duration_cast<std::chrono::milliseconds>(now - lastMoveTime).count() > delayThreshold) {
            
            int from = hanoiMoves[currentMoveIndex].first;
            int to = hanoiMoves[currentMoveIndex].second;
            
            int discValue = pegs[from].back();
            pegs[from].pop_back();
            pegs[to].push_back(discValue);
            
            currentMoveIndex++;
            lastMoveTime = now;
        }
    }

    // --- Rendering Methods ---

    void drawText(const std::string& str, float x, float y, unsigned int size, sf::Color color) {
        sf::Text text(font);
        text.setString(str);
        text.setCharacterSize(size);
        text.setPosition({x, y});
        text.setFillColor(color);
        window.draw(text);
    }

    void render() {
        window.clear(sf::Color(18, 18, 18));

        if (currentMode == AppMode::Menu) {
            renderMenu();
        } else if (currentMode == AppMode::Sorting) {
            if (!isSorted) {
                runSortingAlgorithm(); 
            } else {
                renderSortingFrame(-1, -1); // Render all green when finished
                drawText("ESC : Return to Menu", 10, 10, 20, sf::Color::White);
            }
        } else if (currentMode == AppMode::Hanoi) {
            updateHanoi();
            renderHanoi();
            drawText("ESC : Return to Menu", 10, 10, 20, sf::Color::White);
        }

        window.display();
    }

    void renderMenu() {
        std::string sortName = (currentSort == SortAlgorithm::Bubble) ? "Bubble Sort" : "Selection Sort";
        
        drawText("SDE VISUALIZER DASHBOARD", 200, 50, 50, sf::Color::White);
        drawText("1: START SORTING", 200, 150, 40, sf::Color(52, 152, 219));
        drawText("2: START HANOI", 200, 250, 40, sf::Color(231, 76, 60));
        
        drawText("CONTROLS:", 200, 360, 30, sf::Color(149, 165, 166));
        drawText("UP / DOWN  : Animation Delay (" + std::to_string(animationDelayMs) + " ms)", 200, 410, 24, sf::Color::White);
        drawText("LEFT / RIGHT: Elements (Sort: " + std::to_string(arraySize) + " | Hanoi: " + std::to_string(discCount) + ")", 200, 460, 24, sf::Color::White);
        drawText("S KEY       : Sorting Algorithm (" + sortName + ")", 200, 510, 24, sf::Color::White);
    }

    void renderSortingFrame(int activeIndex1, int activeIndex2, int sortedBoundary = -1) {
        window.clear(sf::Color(18, 18, 18));
        float barWidth = (float)windowWidth / arraySize;

        for (int k = 0; k < arraySize; ++k) {
            float barHeight = (float)sortArray[k] * ((float)windowHeight / arraySize);
            sf::RectangleShape bar({barWidth - 1.0f, barHeight});
            bar.setPosition({k * barWidth, windowHeight - barHeight});

            if (isSorted) {
                bar.setFillColor(sf::Color(46, 204, 113)); // Green
            } else if (k == activeIndex1) {
                bar.setFillColor(sf::Color::Red);
            } else if (k == activeIndex2) {
                bar.setFillColor(sf::Color::Magenta); // Used for Selection Sort minimum
            } else if (sortedBoundary != -1 && k < sortedBoundary) {
                bar.setFillColor(sf::Color(46, 204, 113)); // Sorted portion
            } else {
                bar.setFillColor(sf::Color(52, 152, 219)); // Default Blue
            }
            
            window.draw(bar);
        }
        window.display();
    }

    void renderHanoi() {
        for (int i = 0; i < 3; ++i) {
            // Draw Peg
            sf::RectangleShape pegBase({20, 400});
            pegBase.setPosition({windowWidth / 6.0f + i * (windowWidth / 3.0f) - 10, 150});
            pegBase.setFillColor(sf::Color(149, 165, 166));
            window.draw(pegBase);

            // Draw Discs
            for (size_t j = 0; j < pegs[i].size(); ++j) {
                float discWidth = 40 + pegs[i][j] * (250.0f / discCount);
                sf::RectangleShape disc({discWidth, 25});
                disc.setPosition({windowWidth / 6.0f + i * (windowWidth / 3.0f) - discWidth / 2, 525 - (float)j * 25});
                disc.setFillColor(sf::Color(231, 76, 60));
                window.draw(disc);
            }
        }
    }
};

int main() {
    AlgorithmVisualizer app;
    app.run();
    return 0;
}
