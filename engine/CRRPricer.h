#ifndef CRR_PRICER_H
#define CRR_PRICER_H
#include "Option.h"
#include "BinaryTree.h"

class CRRPricer {
private:
    const Option* _option;
    int _depth;
    double _asset_price;
    long double _log_up;
    long double _log_down;
    long double _log_risk_free;
    double _q;
    BinaryTree<double> _prices;
    BinaryTree<bool> _exercise;
    bool _computed = false;

    void validateOption() const;
    double assetPrice(int n, int i) const;
    void checkComputedNode(int n, int i) const;

public:
    CRRPricer(Option* option, int depth, double asset_price,
              double up, double down, double interest_rate);
    CRRPricer(Option* option, int depth, double asset_price,
              double r, double volatility);
    void compute();
    double getSpot(int n, int i) const {
        checkComputedNode(n, i);
        return assetPrice(n, i);
    }
    double get(int n, int i) const;
    bool getExercise(int n, int i) const;
    double operator()(bool closed_form = false);

private:
    template <typename B, std::enable_if_t<!std::is_same_v<std::decay_t<B>, bool>, int> = 0>
    double operator()(B) = delete;
    template <typename N, typename I,
        std::enable_if_t<finance_detail::invalid_index<N> ||
                         finance_detail::invalid_index<I>, int> = 0>
    double get(N, I) const = delete;
    template <typename N, typename I,
        std::enable_if_t<finance_detail::invalid_index<N> ||
                         finance_detail::invalid_index<I>, int> = 0>
    bool getExercise(N, I) const = delete;
    template <typename P, typename N, typename S, typename U, typename D, typename R,
        std::enable_if_t<finance_detail::invalid_index<N> ||
            finance_detail::invalid_number<S> || finance_detail::invalid_number<U> ||
            finance_detail::invalid_number<D> || finance_detail::invalid_number<R>, int> = 0>
    CRRPricer(P, N, S, U, D, R) = delete;
    template <typename P, typename N, typename S, typename R, typename V,
        std::enable_if_t<finance_detail::invalid_index<N> ||
            finance_detail::invalid_number<S> || finance_detail::invalid_number<R> ||
            finance_detail::invalid_number<V>, int> = 0>
    CRRPricer(P, N, S, R, V) = delete;
};
#endif

