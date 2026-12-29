#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <vector>

namespace Input
{
    struct Point
    {
        float x{};
        float y{};
    };

    using Stroke = std::vector<Point>;
    using Drawing = std::vector<Stroke>;

    struct SymbolMatch
    {
        std::string name;
        // Maximum of both directed mean distances; smaller is better.
        float distance{};
    };

    struct SymbolResult
    {
        Drawing drawing;
        // Empty when no reference is sufficiently similar, including clicks.
        std::optional<SymbolMatch> match;
        // First to last point of non-degenerate strokes, including internal pauses.
        std::chrono::steady_clock::duration drawingDuration{};
    };

    class SymbolInputHelper
    {
    public:
        using Clock = std::chrono::steady_clock;
        using TimePoint = Clock::time_point;

        explicit SymbolInputHelper(
            std::chrono::milliseconds releaseTimeout = std::chrono::milliseconds{500},
            float maxDistance = 0.08f);

        // Register another example under the same name to accept more variants.
        // Throws std::invalid_argument for empty names or drawings without lines.
        void addSymbol(std::string name, const Drawing& reference);

        [[nodiscard]] std::optional<SymbolMatch> recognize(const Drawing& drawing) const;

        // Physical distance between neighbouring input positions (one terminal
        // cell diagonal), used as a minimum closure and edge tolerance for triangles.
        void setInputStep(float step);
        [[nodiscard]] float inputStep() const { return inputStep_; }

        // Feed only left-button presses, moves and releases. Coordinates must
        // use the same aspect ratio as references. All calls use one UI thread.
        // A new press after the deadline returns the PREVIOUS symbol's result
        // and starts the next drawing immediately, without losing the press.
        [[nodiscard]] std::optional<SymbolResult> pointerDown(
            Point position, TimePoint now = Clock::now());
        void pointerMove(Point position, TimePoint now = Clock::now());
        void pointerUp(Point position, TimePoint now = Clock::now());

        // Call every frame/timer tick, even when there are no mouse events.
        // Returns exactly once per completed drawing, never while held down.
        [[nodiscard]] std::optional<SymbolResult> update(TimePoint now = Clock::now());

        void cancel();
        [[nodiscard]] bool isDrawing() const { return pressed_; }
        [[nodiscard]] const Drawing& pendingDrawing() const { return drawing_; }

    private:
        struct Reference
        {
            std::string name;
            std::vector<Point> points;
        };

        std::chrono::milliseconds releaseTimeout_;
        float maxDistance_;
        float inputStep_ = 0.f;
        std::vector<Reference> references_;
        Drawing drawing_;
        TimePoint strokeStart_{};
        std::optional<TimePoint> firstPoint_;
        TimePoint lastPoint_{};
        std::optional<TimePoint> releasedAt_;
        bool pressed_ = false;
    };
}
