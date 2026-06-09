#include "Visualizer.hpp"

#include <algorithm>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace {
    const unsigned int WindowWidth = 1120;
    const unsigned int WindowHeight = 700;
    const int GridRows = 18;
    const int GridCols = 28;
    const int CellSize = 28;
    const float GridLeft = 24.f;
    const float GridTop = 124.f;
    const float PanelX = 842.f;
    const float PanelY = 100.f;
    const float PanelWidth = 252.f;
    const float ButtonHeight = 30.f;
    const float ButtonGap = 10.f;
    const float MiniPanelWidth = 248.f;
    const float MiniPanelHeight = 216.f;
    const float MiniCellSize = 8.f;

    const sf::Color AppBackground(241, 245, 249);
    const sf::Color TopBar(15, 23, 42);
    const sf::Color PanelFill(255, 255, 255);
    const sf::Color PanelBorder(203, 213, 225);
    const sf::Color TextDark(15, 23, 42);
    const sf::Color TextMuted(100, 116, 139);
    const sf::Color GridLine(226, 232, 240);
    const sf::Color CellEmpty(255, 255, 255);
    const sf::Color CellWall(30, 41, 59);
    const sf::Color CellVisited(147, 197, 253);
    const sf::Color CellPath(250, 204, 21);
    const sf::Color CellStart(22, 163, 74);
    const sf::Color CellTarget(225, 29, 72);

    float gridWidth() {
        return static_cast<float>(GridCols * CellSize);
    }

    float gridHeight() {
        return static_cast<float>(GridRows * CellSize);
    }
}

Visualizer::Visualizer()
    : window_(sf::VideoMode(WindowWidth, WindowHeight),
              "Shortest Path Visualizer",
              sf::Style::Titlebar | sf::Style::Close),
      grid_(GridRows, GridCols),
      selectedAlgorithm_(AlgorithmType::Bfs),
      speed_(SpeedMode::Average),
      tool_(ToolMode::Wall),
      fullscreen_(false),
      dragAction_(DragAction::None),
      mouseEditing_(false),
      paintWallValue_(true),
      hasResult_(false),
      compareMode_(false),
      compareAnimationRunning_(false),
      animationRunning_(false),
      paused_(false),
      showingPath_(false),
      visitedCursor_(0),
      pathCursor_(0),
      elapsedMs_(0.0),
      status_("Draw walls, choose an algorithm, then visualize.") {
    window_.setFramerateLimit(60);
    updateView();
    font_.loadFromFile("arial.ttf");
    resetMarks();
}

void Visualizer::run() {
    while (window_.isOpen()) {
        layoutButtons();

        sf::Event event;
        while (window_.pollEvent(event)) {
            handleEvent(event);
        }

        if (compareMode_ && compareAnimationRunning_ && !paused_) {
            advanceCompareAnimation(cellsPerStep());
        } else if (animationRunning_ && !paused_) {
            advanceAnimation(cellsPerStep());
        }

        draw();
    }
}

void Visualizer::layoutButtons() {
    buttons_.clear();
    const float half = (PanelWidth - ButtonGap) / 2.f;
    const float third = (PanelWidth - ButtonGap * 2.f) / 3.f;

    buttons_.push_back(UiButton("alg_bfs", "BFS", PanelX, 122.f, half, ButtonHeight));
    buttons_.push_back(UiButton("alg_dfs", "DFS", PanelX + half + ButtonGap, 122.f, half, ButtonHeight));
    buttons_.push_back(UiButton("alg_dijkstra", "Dijkstra", PanelX, 156.f, half, ButtonHeight));
    buttons_.push_back(UiButton("alg_astar", "A*", PanelX + half + ButtonGap, 156.f, half, ButtonHeight));
    buttons_.push_back(UiButton("alg_floyd", "Floyd-Warshall", PanelX, 190.f, PanelWidth, ButtonHeight));

    buttons_.push_back(UiButton("visualize", "Visualize", PanelX, 252.f, half, ButtonHeight));
    buttons_.push_back(UiButton("compare", "Compare All", PanelX + half + ButtonGap, 252.f, half, ButtonHeight));
    buttons_.push_back(UiButton("pause", paused_ ? "Resume" : "Pause", PanelX, 286.f, half, ButtonHeight));
    buttons_.push_back(UiButton("step", "Step", PanelX + half + ButtonGap, 286.f, half, ButtonHeight));
    buttons_.push_back(UiButton("clear_path", "Clear Path", PanelX, 320.f, half, ButtonHeight));
    buttons_.push_back(UiButton("random", "Random Maze", PanelX + half + ButtonGap, 320.f, half, ButtonHeight));
    buttons_.push_back(UiButton("clear_walls", "Clear Walls", PanelX, 354.f, half, ButtonHeight));
    buttons_.push_back(UiButton("clear_board", "Clear Board", PanelX + half + ButtonGap, 354.f, half, ButtonHeight));
    buttons_.push_back(UiButton("fullscreen", fullscreen_ ? "Exit Fullscreen" : "Fullscreen", PanelX, 388.f, PanelWidth, ButtonHeight));

    buttons_.push_back(UiButton("speed_slow", "Slow", PanelX, 448.f, third, ButtonHeight));
    buttons_.push_back(UiButton("speed_avg", "Average", PanelX + third + ButtonGap, 448.f, third, ButtonHeight));
    buttons_.push_back(UiButton("speed_fast", "Fast", PanelX + (third + ButtonGap) * 2.f, 448.f, third, ButtonHeight));

    buttons_.push_back(UiButton("tool_wall", "Wall", PanelX, 512.f, half, ButtonHeight));
    buttons_.push_back(UiButton("tool_erase", "Erase", PanelX + half + ButtonGap, 512.f, half, ButtonHeight));
    buttons_.push_back(UiButton("tool_start", "Move Start", PanelX, 546.f, half, ButtonHeight));
    buttons_.push_back(UiButton("tool_target", "Move Target", PanelX + half + ButtonGap, 546.f, half, ButtonHeight));

    for (std::size_t i = 0; i < buttons_.size(); ++i) {
        UiButton& button = buttons_[i];
        button.selected =
            (button.id == "alg_bfs" && selectedAlgorithm_ == AlgorithmType::Bfs) ||
            (button.id == "alg_dfs" && selectedAlgorithm_ == AlgorithmType::Dfs) ||
            (button.id == "alg_dijkstra" && selectedAlgorithm_ == AlgorithmType::Dijkstra) ||
            (button.id == "alg_astar" && selectedAlgorithm_ == AlgorithmType::AStar) ||
            (button.id == "alg_floyd" && selectedAlgorithm_ == AlgorithmType::FloydWarshall) ||
            (button.id == "speed_slow" && speed_ == SpeedMode::Slow) ||
            (button.id == "speed_avg" && speed_ == SpeedMode::Average) ||
            (button.id == "speed_fast" && speed_ == SpeedMode::Fast) ||
            (button.id == "tool_wall" && tool_ == ToolMode::Wall) ||
            (button.id == "tool_erase" && tool_ == ToolMode::Erase) ||
            (button.id == "tool_start" && tool_ == ToolMode::Start) ||
            (button.id == "tool_target" && tool_ == ToolMode::Target);

        if (button.id == "pause" || button.id == "step") {
            button.enabled = hasResult_ || compareMode_;
        }
    }
}

void Visualizer::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::Closed) {
        window_.close();
        return;
    }

    if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Escape) {
            window_.close();
        } else if (event.key.code == sf::Keyboard::Space) {
            if ((hasResult_ && animationRunning_) || (compareMode_ && compareAnimationRunning_)) {
                togglePause();
            } else {
                startVisualization();
            }
        } else if (event.key.code == sf::Keyboard::C) {
            clearVisualization();
        } else if (event.key.code == sf::Keyboard::F11 || event.key.code == sf::Keyboard::F) {
            toggleFullscreen();
        } else if (event.key.code == sf::Keyboard::A) {
            startCompareVisualization();
        } else if (event.key.code == sf::Keyboard::Num1) {
            selectedAlgorithm_ = AlgorithmType::Bfs;
            clearVisualization();
        } else if (event.key.code == sf::Keyboard::Num2) {
            selectedAlgorithm_ = AlgorithmType::Dfs;
            clearVisualization();
        } else if (event.key.code == sf::Keyboard::Num3) {
            selectedAlgorithm_ = AlgorithmType::Dijkstra;
            clearVisualization();
        } else if (event.key.code == sf::Keyboard::Num4) {
            selectedAlgorithm_ = AlgorithmType::AStar;
            clearVisualization();
        } else if (event.key.code == sf::Keyboard::Num5) {
            selectedAlgorithm_ = AlgorithmType::FloydWarshall;
            clearVisualization();
        }
        return;
    }

    if (event.type == sf::Event::MouseButtonPressed) {
        sf::Vector2f mouse = mouseToWorld(event.mouseButton.x, event.mouseButton.y);
        for (std::size_t i = 0; i < buttons_.size(); ++i) {
            if (buttons_[i].contains(mouse)) {
                handleButton(buttons_[i].id);
                return;
            }
        }

        Coord cell;
        if (compareMode_) {
            status_ = "Clear Path to edit the board, or run another comparison.";
            return;
        }

        if (mouseToCell(mouse, cell)) {
            beginGridEdit(cell, event.mouseButton.button);
        }
        return;
    }

    if (event.type == sf::Event::MouseMoved && mouseEditing_) {
        Coord cell;
        if (mouseToCell(mouseToWorld(event.mouseMove.x, event.mouseMove.y), cell)) {
            updateGridEdit(cell);
        }
        return;
    }

    if (event.type == sf::Event::MouseButtonReleased) {
        finishGridEdit();
    }
}

void Visualizer::handleButton(const std::string& id) {
    if (id == "alg_bfs") {
        selectedAlgorithm_ = AlgorithmType::Bfs;
        clearVisualization();
    } else if (id == "alg_dfs") {
        selectedAlgorithm_ = AlgorithmType::Dfs;
        clearVisualization();
    } else if (id == "alg_dijkstra") {
        selectedAlgorithm_ = AlgorithmType::Dijkstra;
        clearVisualization();
    } else if (id == "alg_astar") {
        selectedAlgorithm_ = AlgorithmType::AStar;
        clearVisualization();
    } else if (id == "alg_floyd") {
        selectedAlgorithm_ = AlgorithmType::FloydWarshall;
        clearVisualization();
    } else if (id == "visualize") {
        startVisualization();
    } else if (id == "compare") {
        startCompareVisualization();
    } else if (id == "pause") {
        togglePause();
    } else if (id == "step") {
        stepOnce();
    } else if (id == "clear_path") {
        clearVisualization();
    } else if (id == "random") {
        makeRandomMaze();
    } else if (id == "clear_walls") {
        clearWalls();
    } else if (id == "clear_board") {
        clearBoard();
    } else if (id == "fullscreen") {
        toggleFullscreen();
    } else if (id == "speed_slow") {
        speed_ = SpeedMode::Slow;
    } else if (id == "speed_avg") {
        speed_ = SpeedMode::Average;
    } else if (id == "speed_fast") {
        speed_ = SpeedMode::Fast;
    } else if (id == "tool_wall") {
        tool_ = ToolMode::Wall;
    } else if (id == "tool_erase") {
        tool_ = ToolMode::Erase;
    } else if (id == "tool_start") {
        tool_ = ToolMode::Start;
    } else if (id == "tool_target") {
        tool_ = ToolMode::Target;
    }
}

void Visualizer::toggleFullscreen() {
    fullscreen_ = !fullscreen_;

    if (fullscreen_) {
        sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
        window_.create(desktop, "Shortest Path Visualizer", sf::Style::Fullscreen);
        status_ = "Fullscreen mode. Press F11 to return.";
    } else {
        window_.create(sf::VideoMode(WindowWidth, WindowHeight),
                       "Shortest Path Visualizer",
                       sf::Style::Titlebar | sf::Style::Close);
        status_ = "Windowed mode.";
    }

    window_.setFramerateLimit(60);
    updateView();
}

void Visualizer::updateView() {
    sf::View view(sf::FloatRect(0.f, 0.f, static_cast<float>(WindowWidth), static_cast<float>(WindowHeight)));
    window_.setView(view);
}

void Visualizer::startVisualization() {
    clearVisualization();
    result_ = Algorithms::run(selectedAlgorithm_, grid_.snapshot());
    hasResult_ = true;
    animationRunning_ = !result_.visited.empty() || !result_.path.empty();
    paused_ = false;
    showingPath_ = false;
    elapsedMs_ = 0.0;
    animationClock_.restart();
    status_ = result_.message;

    if (!animationRunning_) {
        status_ = result_.message.empty() ? "No visualization steps were produced." : result_.message;
    }
}

void Visualizer::startCompareVisualization() {
    clearVisualization();

    GridSnapshot snapshot = grid_.snapshot();
    AlgorithmType algorithms[5] = {
        AlgorithmType::Bfs,
        AlgorithmType::Dfs,
        AlgorithmType::Dijkstra,
        AlgorithmType::AStar,
        AlgorithmType::FloydWarshall
    };

    compareMode_ = true;
    compareAnimationRunning_ = false;
    compareRuns_.clear();

    for (int i = 0; i < 5; ++i) {
        CompareRun run;
        run.result = Algorithms::run(algorithms[i], snapshot);
        run.visitedMarks.assign(grid_.size(), 0);
        run.pathMarks.assign(grid_.size(), 0);
        run.elapsedMs = 0.0;
        run.running = !run.result.visited.empty() || !run.result.path.empty();
        run.clock.restart();
        compareAnimationRunning_ = compareAnimationRunning_ || run.running;
        compareRuns_.push_back(run);
    }

    paused_ = false;
    status_ = compareAnimationRunning_
        ? "Comparing all algorithms side by side."
        : "No comparison steps were produced.";
}

void Visualizer::togglePause() {
    if (!hasResult_ && !compareMode_) {
        return;
    }
    paused_ = !paused_;
    if (compareMode_) {
        for (std::size_t i = 0; i < compareRuns_.size(); ++i) {
            if (!compareRuns_[i].running) {
                continue;
            }
            if (paused_) {
                compareRuns_[i].elapsedMs += compareRuns_[i].clock.getElapsedTime().asSeconds() * 1000.0;
                compareRuns_[i].clock.restart();
            } else {
                compareRuns_[i].clock.restart();
            }
        }
        status_ = paused_ ? "Comparison paused." : "Comparing all algorithms side by side.";
    } else {
        if (paused_) {
            elapsedMs_ += animationClock_.getElapsedTime().asSeconds() * 1000.0;
            animationClock_.restart();
        } else {
            animationClock_.restart();
        }
        status_ = paused_ ? "Paused." : result_.message;
    }
}

void Visualizer::stepOnce() {
    if (!hasResult_ && !compareMode_) {
        return;
    }

    if (compareMode_) {
        if (!paused_) {
            for (std::size_t i = 0; i < compareRuns_.size(); ++i) {
                if (!compareRuns_[i].running) {
                    continue;
                }
                compareRuns_[i].elapsedMs += compareRuns_[i].clock.getElapsedTime().asSeconds() * 1000.0;
                compareRuns_[i].clock.restart();
            }
        }
        paused_ = true;
        advanceCompareAnimation(1);
        return;
    }

    if (!paused_ && animationRunning_) {
        elapsedMs_ += animationClock_.getElapsedTime().asSeconds() * 1000.0;
        animationClock_.restart();
    }
    paused_ = true;
    advanceAnimation(1);
}

void Visualizer::advanceAnimation(int steps) {
    for (int i = 0; i < steps && animationRunning_; ++i) {
        if (visitedCursor_ < result_.visited.size()) {
            Coord cell = result_.visited[visitedCursor_++];
            if (!grid_.isEndpoint(cell)) {
                visitedMarks_[grid_.index(cell)] = 1;
            }
            continue;
        }

        showingPath_ = true;
        if (pathCursor_ < result_.path.size()) {
            Coord cell = result_.path[pathCursor_++];
            if (!grid_.isEndpoint(cell)) {
                pathMarks_[grid_.index(cell)] = 1;
            }
            continue;
        }

        animationRunning_ = false;
        paused_ = false;
        elapsedMs_ += animationClock_.getElapsedTime().asSeconds() * 1000.0;
        status_ = result_.found ? "Done. The highlighted route is the reconstructed path."
                                : result_.message;
    }
}

void Visualizer::advanceCompareAnimation(int steps) {
    bool anyRunning = false;

    for (std::size_t i = 0; i < compareRuns_.size(); ++i) {
        CompareRun& run = compareRuns_[i];
        if (!run.running) {
            continue;
        }

        run.running = advanceRun(run, steps);
        if (!run.running) {
            run.elapsedMs += run.clock.getElapsedTime().asSeconds() * 1000.0;
        }
        anyRunning = anyRunning || run.running;
    }

    compareAnimationRunning_ = anyRunning;
    if (!compareAnimationRunning_) {
        paused_ = false;
        status_ = "Comparison complete. Each panel shows its own timer and result.";
    }
}

bool Visualizer::advanceRun(CompareRun& run, int steps) {
    for (int i = 0; i < steps; ++i) {
        if (run.visitedCursor < run.result.visited.size()) {
            Coord cell = run.result.visited[run.visitedCursor++];
            if (!grid_.isEndpoint(cell)) {
                run.visitedMarks[grid_.index(cell)] = 1;
            }
            continue;
        }

        run.showingPath = true;
        if (run.pathCursor < run.result.path.size()) {
            Coord cell = run.result.path[run.pathCursor++];
            if (!grid_.isEndpoint(cell)) {
                run.pathMarks[grid_.index(cell)] = 1;
            }
            continue;
        }

        return false;
    }

    return run.visitedCursor < run.result.visited.size() ||
           run.pathCursor < run.result.path.size();
}

void Visualizer::clearVisualization() {
    resetMarks();
    result_ = SearchResult();
    hasResult_ = false;
    compareMode_ = false;
    compareAnimationRunning_ = false;
    compareRuns_.clear();
    animationRunning_ = false;
    paused_ = false;
    showingPath_ = false;
    visitedCursor_ = 0;
    pathCursor_ = 0;
    elapsedMs_ = 0.0;
    status_ = "Ready.";
}

void Visualizer::resetMarks() {
    visitedMarks_.assign(grid_.size(), 0);
    pathMarks_.assign(grid_.size(), 0);
}

void Visualizer::clearWalls() {
    grid_.clearWalls();
    clearVisualization();
    status_ = "Walls cleared.";
}

void Visualizer::clearBoard() {
    grid_.clearBoard();
    clearVisualization();
    status_ = "Board reset.";
}

void Visualizer::makeRandomMaze() {
    grid_.randomWalls(static_cast<unsigned int>(std::time(NULL)), 27);
    clearVisualization();
    status_ = "Random walls generated.";
}

sf::Vector2f Visualizer::mouseToWorld(int x, int y) const {
    return window_.mapPixelToCoords(sf::Vector2i(x, y));
}

bool Visualizer::mouseToCell(const sf::Vector2f& mouse, Coord& out) const {
    float localX = mouse.x - GridLeft;
    float localY = mouse.y - GridTop;
    if (localX < 0.f || localY < 0.f || localX >= gridWidth() || localY >= gridHeight()) {
        return false;
    }

    out = Coord(static_cast<int>(localY) / CellSize, static_cast<int>(localX) / CellSize);
    return grid_.inBounds(out);
}

void Visualizer::beginGridEdit(const Coord& cell, sf::Mouse::Button button) {
    if (animationRunning_) {
        return;
    }

    clearVisualization();
    mouseEditing_ = true;

    if (button == sf::Mouse::Right || tool_ == ToolMode::Erase) {
        dragAction_ = DragAction::EraseWall;
    } else if (tool_ == ToolMode::Start || cell == grid_.start()) {
        dragAction_ = DragAction::MoveStart;
    } else if (tool_ == ToolMode::Target || cell == grid_.target()) {
        dragAction_ = DragAction::MoveTarget;
    } else {
        dragAction_ = DragAction::PaintWall;
        paintWallValue_ = !grid_.isWall(cell);
    }

    applyDragAction(cell);
}

void Visualizer::updateGridEdit(const Coord& cell) {
    applyDragAction(cell);
}

void Visualizer::finishGridEdit() {
    mouseEditing_ = false;
    dragAction_ = DragAction::None;
}

void Visualizer::applyDragAction(const Coord& cell) {
    if (!grid_.inBounds(cell)) {
        return;
    }

    if (dragAction_ == DragAction::PaintWall) {
        grid_.setWall(cell, paintWallValue_);
    } else if (dragAction_ == DragAction::EraseWall) {
        grid_.setWall(cell, false);
    } else if (dragAction_ == DragAction::MoveStart) {
        grid_.setStart(cell);
    } else if (dragAction_ == DragAction::MoveTarget) {
        grid_.setTarget(cell);
    }
}

void Visualizer::draw() {
    window_.clear(AppBackground);
    drawTopBar();
    if (compareMode_) {
        drawCompareGrid();
    } else {
        drawGrid();
    }
    drawPanel();

    sf::Vector2i mousePixel = sf::Mouse::getPosition(window_);
    sf::Vector2f mouse = mouseToWorld(mousePixel.x, mousePixel.y);
    for (std::size_t i = 0; i < buttons_.size(); ++i) {
        buttons_[i].draw(window_, font_, mouse);
    }

    window_.display();
}

void Visualizer::drawTopBar() {
    sf::RectangleShape bar(sf::Vector2f(static_cast<float>(WindowWidth), 88.f));
    bar.setFillColor(TopBar);
    window_.draw(bar);

    drawText("Interactive Shortest Path Visualizer", 28, 24.f, 18.f, sf::Color::White, true);
    drawText("BFS, DFS, Dijkstra, A*, and Floyd-Warshall on one editable grid",
             14,
             26.f,
             55.f,
             sf::Color(203, 213, 225));

    std::stringstream right;
    if (compareMode_) {
        right << "Compare All | " << speedName();
    } else {
        right << Algorithms::name(selectedAlgorithm_) << " | " << speedName() << " | " << toolName();
    }
    drawText(right.str(), 15, 786.f, 34.f, sf::Color(226, 232, 240));
}

void Visualizer::drawGrid() {
    sf::RectangleShape statBar(sf::Vector2f(gridWidth(), 34.f));
    statBar.setPosition(GridLeft, 86.f);
    statBar.setFillColor(PanelFill);
    statBar.setOutlineThickness(1.f);
    statBar.setOutlineColor(PanelBorder);
    window_.draw(statBar);

    std::stringstream stats;
    stats << "Anim " << timerText()
          << "    Visited " << visitedCursor_ << "/" << result_.visited.size()
          << "    Path " << pathCursor_ << "/" << result_.path.size()
          << "    Cost " << (result_.found ? result_.pathCost : 0)
          << "    Compute " << std::fixed << std::setprecision(2) << result_.computeMs << " ms";
    drawText(stats.str(), 14, GridLeft + 12.f, 94.f, TextDark);

    sf::RectangleShape cellShape(sf::Vector2f(static_cast<float>(CellSize - 1), static_cast<float>(CellSize - 1)));
    for (int row = 0; row < grid_.rows(); ++row) {
        for (int col = 0; col < grid_.cols(); ++col) {
            Coord cell(row, col);
            sf::Color fill = CellEmpty;
            if (grid_.isWall(cell)) {
                fill = CellWall;
            } else if (pathMarks_[grid_.index(cell)]) {
                fill = CellPath;
            } else if (visitedMarks_[grid_.index(cell)]) {
                fill = CellVisited;
            }

            cellShape.setPosition(GridLeft + col * CellSize, GridTop + row * CellSize);
            cellShape.setFillColor(fill);
            cellShape.setOutlineThickness(1.f);
            cellShape.setOutlineColor(GridLine);
            window_.draw(cellShape);
        }
    }

    sf::RectangleShape endpoint(sf::Vector2f(static_cast<float>(CellSize - 3), static_cast<float>(CellSize - 3)));
    endpoint.setFillColor(CellStart);
    endpoint.setPosition(GridLeft + grid_.start().col * CellSize + 1.f,
                         GridTop + grid_.start().row * CellSize + 1.f);
    window_.draw(endpoint);
    drawText("S", 16, endpoint.getPosition().x + 9.f, endpoint.getPosition().y + 4.f, sf::Color::White, true);

    endpoint.setFillColor(CellTarget);
    endpoint.setPosition(GridLeft + grid_.target().col * CellSize + 1.f,
                         GridTop + grid_.target().row * CellSize + 1.f);
    window_.draw(endpoint);
    drawText("T", 16, endpoint.getPosition().x + 9.f, endpoint.getPosition().y + 4.f, sf::Color::White, true);

    sf::RectangleShape border(sf::Vector2f(gridWidth(), gridHeight()));
    border.setPosition(GridLeft, GridTop);
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineThickness(2.f);
    border.setOutlineColor(PanelBorder);
    window_.draw(border);

    drawText(status_, 14, GridLeft, GridTop + gridHeight() + 16.f, TextMuted);
}

void Visualizer::drawCompareGrid() {
    drawText("Side-by-side comparison", 18, GridLeft, 94.f, TextDark, true);
    drawText("Anim follows drawing speed. Compute is actual algorithm execution time.",
             13,
             GridLeft + 214.f,
             99.f,
             TextMuted);

    const float startX = GridLeft;
    const float startY = 124.f;
    const float gapX = 18.f;
    const float gapY = 16.f;
    const int columns = 3;

    for (std::size_t i = 0; i < compareRuns_.size(); ++i) {
        int row = static_cast<int>(i) / columns;
        int col = static_cast<int>(i) % columns;
        float x = startX + col * (MiniPanelWidth + gapX);
        float y = startY + row * (MiniPanelHeight + gapY);
        drawMiniGrid(compareRuns_[i], x, y, MiniPanelWidth, MiniPanelHeight);
    }

    drawText(status_, 14, GridLeft, 676.f, TextMuted);
}

void Visualizer::drawMiniGrid(const CompareRun& run, float x, float y, float width, float height) {
    sf::RectangleShape panel(sf::Vector2f(width, height));
    panel.setPosition(x, y);
    panel.setFillColor(PanelFill);
    panel.setOutlineThickness(1.f);
    panel.setOutlineColor(PanelBorder);
    window_.draw(panel);

    drawText(run.result.name, 15, x + 12.f, y + 8.f, TextDark, true);

    double visibleElapsed = run.elapsedMs;
    if (run.running && !paused_) {
        visibleElapsed += run.clock.getElapsedTime().asSeconds() * 1000.0;
    }

    std::stringstream stats;
    stats << "Anim " << formatTimer(visibleElapsed)
          << "  V " << run.visitedCursor << "/" << run.result.visited.size()
          << "  P " << run.pathCursor << "/" << run.result.path.size()
          << "  C " << (run.result.found ? run.result.pathCost : 0);
    drawText(stats.str(), 12, x + 12.f, y + 32.f, TextMuted);

    std::stringstream computeStats;
    computeStats << "Compute " << std::fixed << std::setprecision(2) << run.result.computeMs << " ms";
    drawText(computeStats.str(), 12, x + 12.f, y + 48.f, TextDark);

    if (!run.result.found && !run.result.message.empty() && run.result.path.empty()) {
        drawText("No route", 12, x + width - 72.f, y + 32.f, CellTarget);
    }

    const float gridX = x + 12.f;
    const float gridY = y + 68.f;
    sf::RectangleShape cellShape(sf::Vector2f(MiniCellSize - 1.f, MiniCellSize - 1.f));

    for (int row = 0; row < grid_.rows(); ++row) {
        for (int col = 0; col < grid_.cols(); ++col) {
            Coord cell(row, col);
            sf::Color fill = CellEmpty;
            if (grid_.isWall(cell)) {
                fill = CellWall;
            } else if (run.pathMarks[grid_.index(cell)]) {
                fill = CellPath;
            } else if (run.visitedMarks[grid_.index(cell)]) {
                fill = CellVisited;
            }

            cellShape.setPosition(gridX + col * MiniCellSize, gridY + row * MiniCellSize);
            cellShape.setFillColor(fill);
            cellShape.setOutlineThickness(0.f);
            window_.draw(cellShape);
        }
    }

    sf::RectangleShape endpoint(sf::Vector2f(MiniCellSize - 1.f, MiniCellSize - 1.f));
    endpoint.setFillColor(CellStart);
    endpoint.setPosition(gridX + grid_.start().col * MiniCellSize,
                         gridY + grid_.start().row * MiniCellSize);
    window_.draw(endpoint);

    endpoint.setFillColor(CellTarget);
    endpoint.setPosition(gridX + grid_.target().col * MiniCellSize,
                         gridY + grid_.target().row * MiniCellSize);
    window_.draw(endpoint);

    sf::RectangleShape border(sf::Vector2f(gridWidth() / CellSize * MiniCellSize,
                                           gridHeight() / CellSize * MiniCellSize));
    border.setPosition(gridX, gridY);
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineThickness(1.f);
    border.setOutlineColor(PanelBorder);
    window_.draw(border);
}

void Visualizer::drawPanel() {
    sf::RectangleShape panel(sf::Vector2f(PanelWidth + 24.f, 596.f));
    panel.setPosition(PanelX - 12.f, PanelY - 12.f);
    panel.setFillColor(PanelFill);
    panel.setOutlineThickness(1.f);
    panel.setOutlineColor(PanelBorder);
    window_.draw(panel);

    drawText("Algorithm", 14, PanelX, 102.f, TextDark, true);
    drawText("Controls", 14, PanelX, 232.f, TextDark, true);
    drawText("Speed", 14, PanelX, 424.f, TextDark, true);
    drawText("Tools", 14, PanelX, 488.f, TextDark, true);
    drawText("Legend", 14, PanelX, 592.f, TextDark, true);

    drawLegendItem(PanelX, 616.f, CellStart, "Start");
    drawLegendItem(PanelX + 82.f, 616.f, CellTarget, "Target");
    drawLegendItem(PanelX + 172.f, 616.f, CellWall, "Wall");
    drawLegendItem(PanelX, 642.f, CellVisited, "Visited");
    drawLegendItem(PanelX + 126.f, 642.f, CellPath, "Path");
}

void Visualizer::drawLegendItem(float x, float y, const sf::Color& color, const std::string& label) {
    sf::RectangleShape swatch(sf::Vector2f(14.f, 14.f));
    swatch.setPosition(x, y + 2.f);
    swatch.setFillColor(color);
    swatch.setOutlineThickness(1.f);
    swatch.setOutlineColor(PanelBorder);
    window_.draw(swatch);
    drawText(label, 13, x + 22.f, y, TextMuted);
}

void Visualizer::drawText(const std::string& text,
                          unsigned int size,
                          float x,
                          float y,
                          const sf::Color& color,
                          bool bold) {
    sf::Text drawable(text, font_, size);
    drawable.setFillColor(color);
    if (bold) {
        drawable.setStyle(sf::Text::Bold);
    }
    drawable.setPosition(x, y);
    window_.draw(drawable);
}

int Visualizer::cellsPerStep() const {
    switch (speed_) {
        case SpeedMode::Slow:
            return 1;
        case SpeedMode::Average:
            return 5;
        case SpeedMode::Fast:
            return 18;
    }
    return 5;
}

std::string Visualizer::speedName() const {
    switch (speed_) {
        case SpeedMode::Slow:
            return "Slow";
        case SpeedMode::Average:
            return "Average";
        case SpeedMode::Fast:
            return "Fast";
    }
    return "Average";
}

std::string Visualizer::toolName() const {
    switch (tool_) {
        case ToolMode::Wall:
            return "Wall tool";
        case ToolMode::Erase:
            return "Erase tool";
        case ToolMode::Start:
            return "Move start";
        case ToolMode::Target:
            return "Move target";
    }
    return "Wall tool";
}

std::string Visualizer::timerText() const {
    double visibleElapsed = elapsedMs_;
    if (animationRunning_ && !paused_) {
        visibleElapsed += animationClock_.getElapsedTime().asSeconds() * 1000.0;
    }
    return formatTimer(visibleElapsed);
}

std::string Visualizer::formatTimer(double elapsedMs) const {
    std::stringstream stream;
    stream << std::fixed << std::setprecision(2) << elapsedMs / 1000.0 << "s";
    return stream.str();
}
