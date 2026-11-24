#include <algorithm>

#include "Checker.hpp"



bool isValidPacking(const Instance& instance, const std::vector<Placement>& packing)
{
    std::vector<Box> instanceBoxes = instance.boxes;
    std::vector<Placement> placements = packing;

    size_t instanceSize = instanceBoxes.size();
    size_t placementsSize = placements.size();

    // Intersection and container checks
    for (size_t i = 0; i < placementsSize; ++i) {
        // Container check
        if (!isInsideContainer(placements[i], instance.container))
            return false;
        // Check intersection with other boxes
        for (size_t j = i + 1; j < placementsSize; j++) {
            if (intersects(placements[i], placements[j]))
                return false;
        }
    }

    // sorting both boxes lists by increasing id
    std::sort(instanceBoxes.begin(), instanceBoxes.end(), [](const Box& a, const Box& b){return a.id < b.id;});
    std::sort(placements.begin(), placements.end(), [](const Placement& a, const Placement& b){return a.orientedBox.id < b.orientedBox.id;});

    size_t instanceIndex = 0;
    // iterate through all packed boxes
    for (size_t packingIndex = 0; packingIndex < placementsSize; ++packingIndex) {
        const OrientedBox& currentBox = placements[packingIndex].orientedBox;
        // Check unicity
        if (packingIndex > 0 && (currentBox.id == placements[packingIndex - 1].orientedBox.id))
            return false;
        
        // Check if the box belongs to the instance
        // Go through the list of boxes in the instance of smaller indexes
        while (instanceIndex < instanceSize && currentBox.id > instanceBoxes[instanceIndex].id)
            instanceIndex++;
        // At this point either the current box has been reached or it is not in the instance
        if (instanceIndex == instanceSize || currentBox.id != instanceBoxes[instanceIndex].id)
            return false;

        // Since it is in the packing, we check the validity of the orientation
        if (!isOrientation(instanceBoxes[instanceIndex], currentBox))
            return false;
    }

    return true;
}