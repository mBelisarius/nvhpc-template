#include <iostream>
#include <vector>
#include <cstdlib>
#include <openacc.h>

using Index = std::ptrdiff_t;

// This function computes the SAXPY operation (Y = a*X + Y) using OpenACC.
// The '#pragma acc parallel loop' directive tells the compiler to parallelize
// the loop across the available accelerator cores.
//
// - 'copyin(x[0:n])': Data for vector 'x' is copied from the host to the device
//   before the loop starts. 'x' is read-only within the kernel.
// - 'copy(y[0:n])': Data for vector 'y' is copied from the host to the device
//   before the loop, and the modified data is copied back to the host after
//   the loop completes.
void saxpy(Index n, float a, const float* x, float* y) {
    #pragma acc parallel loop copyin(x[0:n]) copy(y[0:n])
    for (Index i = 0; i < n; ++i) {
        y[i] = a * x[i] + y[i];
    }
}

int main(int argc, char* argv[]) {
    // Explicitly initialize the default accelerator device.
    acc_init(acc_device_default);

    // Define the size of the vectors
    Index n = 1 << 28; // 1,048,576 elements

    std::cout << "Starting SAXPY example with OpenACC." << std::endl;
    std::cout << "Vector size: " << n << std::endl;

    // Allocate and initialize vectors on the host
    std::vector<float> x(n, 1.0f);
    std::vector<float> y(n, 2.0f);
    float a = 3.0f;

    // Perform the SAXPY computation on the accelerator
    saxpy(n, a, x.data(), y.data());

    // --- Verification ---
    // Check the result for correctness on the host.
    // We will check the first and last elements as a quick verification.
    bool success = true;
    float expected_value = a * 1.0f + 2.0f;

    if (y[0] != expected_value || y[n - 1] != expected_value) {
        std::cout << "Verification failed!" << std::endl;
        std::cout << "Expected y[0] = " << expected_value << ", but got " << y[0] << std::endl;
        std::cout << "Expected y[n-1] = " << expected_value << ", but got " << y[n-1] << std::endl;
        success = false;
    }

    if (success) {
        std::cout << "Verification successful!" << std::endl;
        std::cout << "y[0] = " << y[0] << std::endl;
    }

    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
