#pragma once
#include "../AudioEffect.h"
#include <iostream>

class MeanSmoothing : public AudioEffect
{
public:
    explicit MeanSmoothing(uint16_t points) : points(points)
    {
        if (points == 0)
        {
            std::cout << "[Warning]: Mean smoothing points set to 0.\n";
        }
    }

    // (2k + 1)^-1 * Sum from t-k to t+k (x_i)
    void process(AudioData &data) override
    {
        const auto input = data.samples;
        const int n = static_cast<int>(input.size());
        const int p = static_cast<int>(points);

        std::vector<float> output(n);

        double sum = 0.0;
        int left = 0;
        int right = std::min(n - 1, p);

        for (int j = left; j <= right; ++j)
        {
            sum += input[j];
        }

        for (int i = 0; i < n; ++i)
        {
            output[i] = static_cast<float>(sum / (right - left + 1));

            int oldLeft = left;
            left = std::max(0, i + 1 - p);
            right = std::min(n - 1, i + 1 + p);

            for (int j = oldLeft; j < left; ++j)
            {
                sum -= input[j];
            }

            int oldRight = std::min(n - 1, i + p);
            for (int j = oldRight + 1; j <= right; ++j)
            {
                sum += input[j];
            }
        }

        data.samples = std::move(output);
    }

private:
    uint16_t points;
};