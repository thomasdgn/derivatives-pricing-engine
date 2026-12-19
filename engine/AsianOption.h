#ifndef ASIAN_OPTION_H
#define ASIAN_OPTION_H
#include "Option.h"

class AsianOption : public Option {
private:
    std::vector<double> _time_steps;
    static double validatedExpiry(const std::vector<double>& time_steps);

public:
    explicit AsianOption(const std::vector<double>& time_steps);
    const std::vector<double>& getTimeSteps() const;
    double payoffPath(const std::vector<double>& asset_prices) const override final;
    bool isAsianOption() const override;
};
#endif

