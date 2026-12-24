// DEFENCE: virtual functions work without heap and without code before main()
// WITHOUT IT: a virtual destructor references operator delete, which needs the heap and breaks the link
// CAUGHT BY: - (must build: operator delete and pure virtual calls end in BOARD_ASSERT)
// EXPECT: BUILD_OK

namespace {

// Interface for global objects: protected non-virtual destructor keeps derived classes trivially destructible
class Shape {
public:
    virtual int Area() const = 0;

protected:
    constexpr Shape() = default;
    ~Shape() = default;
};

class Square final : public Shape {
public:
    constexpr explicit Square(int side) : m_side(side) {}
    int Area() const override { return m_side * m_side; }

private:
    int m_side;
};

constinit Square s_square{3};

// Interface for local objects: a virtual destructor is fine when the object lives on the stack
class Sensor {
public:
    virtual ~Sensor() = default;
    virtual int Read() const = 0;
};

class FakeSensor final : public Sensor {
public:
    int Read() const override { return 7; }
};

volatile int s_output = 0;

} // namespace

int main()
{
    const Shape* shape = &s_square;

    FakeSensor fake;
    const Sensor& sensor = fake;

    s_output = shape->Area() + sensor.Read();

    while (true) {
    }
}
