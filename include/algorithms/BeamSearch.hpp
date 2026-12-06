#pragma once

#include "geometry/Box.hpp"
#include "Instance.hpp"
#include "metrics/Metrics.hpp"
#include "algorithms/PartialPacking.hpp"
#include "algorithms/Scores.hpp"
#include "algorithms/Evaluations.hpp"
#include "algorithms/beam/ExtensionSelection.hpp"


/**
 * @brief Constructs a packing using beam search.
 *
 * Processes boxes in the order provided by the instance. At each
 * iteration, candidate extensions are evaluated and selected to
 * construct the next beam.
 * A box is skipped in a branch if no feasible placement is found.
 *
 * @param instance Packing instance containing the container and the
 *                 ordered list of boxes.
 * @param beamWidth Maximum number of partial packings retained at
 *                  each iteration. Must be strictly positive.
 * @param strategy Strategy used to generate and update extreme points.
 * @param scoreFunction Geometric scoring function used to evaluate
 *                      placements and break ties between extensions.
 *                      Lower scores are preferred.
 * @param evaluation Evaluation of partial packings, including the
 *                   optional empty-space capacity estimation method.
 *                   Higher evaluation scores are preferred.
 * @param stats Optional pointer to search statistics. If nullptr,
 *              no statistics are collected.
 * @param selectionConfig Extension selection parameters controlling
 *                        the candidate pool size and diversification.
 *                        Defaults to classical beam search.
 *
 * @return Placements of the best packing found.
 *
 * @throws std::invalid_argument If the beam width or the selection
 *                               configuration is invalid.
 */
std::vector<Placement> beamSearch(const Instance& instance, std::size_t beamWidth, ExtremePointStrategy strategy, const ScoreFunction& scoreFunction, const Evaluation& evaluation, SearchStats* stats = nullptr, const BeamSelectionConfig& selectionConfig = {});