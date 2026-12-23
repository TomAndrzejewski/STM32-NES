// DEFENCE: no thread-safe guards around function-local statics
// WITHOUT IT: first call takes a lock from the C++ runtime, a first call from an interrupt during a first call from the main loop deadlocks
// CAUGHT BY: compiler (-fno-threadsafe-statics), symbol check if the flag is ever removed
// EXPECT: BUILD_OK

volatile int s_sensor = 5;
volatile int s_output = 0;

int ReadCalibration()
{
    return s_sensor * 3;
}

int Calibration()
{
    // Initialized on the first call, guarded by a plain flag only
    static int calibration = ReadCalibration();
    return calibration;
}

int main()
{
    s_output = Calibration();

    while (true) {
    }
}
