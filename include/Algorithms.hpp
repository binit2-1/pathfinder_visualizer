#ifndef ALGORITHMS_HPP
#define ALGORITHMS_HPP

#include "Types.hpp"

#include <string>

namespace Algorithms {
    std::string name(AlgorithmType algorithm);
    SearchResult run(AlgorithmType algorithm, const GridSnapshot& grid);
}

#endif
