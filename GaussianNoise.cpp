#include <random>

class GaussianNoise {
public:
    GaussianNoise(float mean, float stddev)
        : gen(std::random_device{}()), dist(mean, stddev) {}

    float generate() {
        return dist(gen);
    }

private:
    std::mt19937 gen;
    std::normal_distribution<float> dist;
};