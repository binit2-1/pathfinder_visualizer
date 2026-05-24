#ifndef VISUALIZER_HPP
#define VISUALIZER_HPP

#include "Algorithms.hpp"
#include "Button.hpp"
#include "Grid.hpp"

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

enum class SpeedMode {
    Slow,
    Average,
    Fast
};

enum class ToolMode {
    Wall,
    Erase,
    Start,
    Target
};

enum class DragAction {
    None,
    PaintWall,
    EraseWall,
    MoveStart,
    MoveTarget
};

struct CompareRun {
    SearchResult result;
    std::vector<unsigned char> visitedMarks;
    std::vector<unsigned char> pathMarks;
    sf::Clock clock;
    std::size_t visitedCursor;
    std::size_t pathCursor;
    double elapsedMs;
    bool running;
    bool showingPath;

    CompareRun()
        : visitedCursor(0),
          pathCursor(0),
          elapsedMs(0.0),
          running(false),
          showingPath(false) {}
};

class Visualizer {
public:
    Visualizer();
    void run();

private:
    void layoutButtons();
    void handleEvent(const sf::Event& event);
    void handleButton(const std::string& id);
    void toggleFullscreen();
    void updateView();
    void startVisualization();
    void startCompareVisualization();
    void togglePause();
    void stepOnce();
    void advanceAnimation(int steps);
    void advanceCompareAnimation(int steps);
    bool advanceRun(CompareRun& run, int steps);
    void clearVisualization();
    void resetMarks();
    void clearWalls();
    void clearBoard();
    void makeRandomMaze();

    sf::Vector2f mouseToWorld(int x, int y) const;
    bool mouseToCell(const sf::Vector2f& mouse, Coord& out) const;
    void beginGridEdit(const Coord& cell, sf::Mouse::Button button);
    void updateGridEdit(const Coord& cell);
    void finishGridEdit();
    void applyDragAction(const Coord& cell);

    void draw();
    void drawTopBar();
    void drawGrid();
    void drawCompareGrid();
    void drawMiniGrid(const CompareRun& run, float x, float y, float width, float height);
    void drawPanel();
    void drawLegendItem(float x, float y, const sf::Color& color, const std::string& label);
    void drawText(const std::string& text,
                  unsigned int size,
                  float x,
                  float y,
                  const sf::Color& color,
                  bool bold = false);

    int cellsPerStep() const;
    std::string speedName() const;
    std::string toolName() const;
    std::string timerText() const;
    std::string formatTimer(double elapsedMs) const;

    sf::RenderWindow window_;
    sf::Font font_;
    Grid grid_;
    AlgorithmType selectedAlgorithm_;
    SpeedMode speed_;
    ToolMode tool_;
    bool fullscreen_;
    DragAction dragAction_;
    bool mouseEditing_;
    bool paintWallValue_;

    SearchResult result_;
    bool hasResult_;
    bool compareMode_;
    bool compareAnimationRunning_;
    bool animationRunning_;
    bool paused_;
    bool showingPath_;
    sf::Clock animationClock_;
    std::size_t visitedCursor_;
    std::size_t pathCursor_;
    double elapsedMs_;
    std::string status_;

    std::vector<unsigned char> visitedMarks_;
    std::vector<unsigned char> pathMarks_;
    std::vector<CompareRun> compareRuns_;
    std::vector<UiButton> buttons_;
};

#endif
