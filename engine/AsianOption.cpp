#include "AsianOption.h"

double AsianOption::validatedExpiry(const std::vector<double>& time_steps)
{
    if (time_steps.empty())
        throw std::invalid_argument("At least one fixing date is required.");
    double previous = 0.0;
    for (double time : time_steps) {
        finance_detail::requirePositive(time, "Fixing date");
        if (time <= previous)
            throw std::invalid_argument("Fixing dates must be strictly increasing.");
        previous = time;
    }
    return previous;
}
AsianOption::AsianOption(const std::vector<double>& time_steps)
    : Option(validatedExpiry(time_steps)), _time_steps(time_steps)
{
}
const std::vector<double>& AsianOption::getTimeSteps() const { return _time_steps; }

double AsianOption::payoffPath(const std::vector<double>& asset_prices) const
{
    if (asset_prices.size() != _time_steps.size())
        throw std::invalid_argument("One price is required for each fixing date.");
    // Compute a mean without first summing potentially large prices.
    long double mean = 0.0L;
    std::size_t count = 0;
    for (double price : asset_prices) {
        finance_detail::requireNonNegative(price, "Path price");
        mean += (static_cast<long double>(price) - mean) / ++count;
    }
    return payoff(finance_detail::checkedResult(mean));
}
bool AsianOption::isAsianOption() const { return true; }

