// DEFENCE: no RTTI
// WITHOUT IT: type info and names of every polymorphic class stored in Flash, dynamic_cast walks them at runtime
// CAUGHT BY: compiler (-fno-rtti)
// EXPECT: -fno-rtti

class Base {
public:
    virtual ~Base() = default;
    virtual int Id() const { return 0; }
};

class Derived : public Base {
public:
    int Id() const override { return 1; }
};

Derived s_derived;
Base* volatile s_base = &s_derived;

int main()
{
    Derived* derived = dynamic_cast<Derived*>(s_base);
    (void)derived;

    while (true) {
    }
}
