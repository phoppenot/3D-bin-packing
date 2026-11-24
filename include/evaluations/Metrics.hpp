#pragma once

#include <chrono>
#include <utility>

#include "geometry/Container.hpp"
#include "io/Instance.hpp"

template <typename Func, typename... Args>
double measureRuntime(Func&& func, Args&&... args)
{
    const auto start = std::chrono::steady_clock::now();

    std::forward<Func>(func)(std::forward<Args>(args)...);

    const auto end = std::chrono::steady_clock::now();

    return std::chrono::duration<double, std::milli>(end - start).count();
}

// Returns the ratio between the volume occupied by the boxes and the container volume
double volumeUtilization(const std::vector<Placement>& packing, const Container& container);

// Returns the number of boxes placed in the packing
std::size_t placedBoxes(const std::vector<Placement>& packing);

// Returns the number of boxes in the instance that were not placed in the packing
std::size_t unplacedBoxes(const std::vector<Placement>& packing, const Instance& instance);