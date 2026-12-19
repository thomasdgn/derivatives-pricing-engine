#ifndef MT_H
#define MT_H
#include <random>

class MT
{
  private:
    std::mt19937 _engine;
    std::normal_distribution<double> _normal;

    MT();
    static MT &instance();
    MT(const MT &) = delete;
    MT &operator=(const MT &) = delete;

  public:
    static void seed(unsigned value);
    static double rand_unif();
    static double rand_norm();
};
#endif
