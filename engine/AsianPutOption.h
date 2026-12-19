#ifndef ASIAN_PUT_OPTION_H
#define ASIAN_PUT_OPTION_H
#include "AsianOption.h"

class AsianPutOption : public AsianOption {
private:
    double _strike;
public:
    AsianPutOption(const std::vector<double>& time_steps, double strike);
    using AsianOption::payoff;
    double payoff(double asset_price) const override;

private:
    template <typename K, std::enable_if_t<finance_detail::invalid_number<K>, int> = 0>
    AsianPutOption(const std::vector<double>&, K) = delete;
};
#endif

