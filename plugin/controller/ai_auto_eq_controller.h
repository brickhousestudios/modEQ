/* Copyright 2018-2020 Tobias Hienzsch
 *
 * modEQ is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * modEQ is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with modEQ. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "modEQ.hpp"
#include "../modEQ_processor.h"
#include "../view/ai_auto_eq_view.h"

namespace tobanteAudio
{
/**
 * @brief Controller for AI Auto-EQ view
 *
 * Handles user interactions and connects the view to the processor
 */
class AIAutoEQController : private Timer
{
public:
    AIAutoEQController(ModEQProcessor& p, AIAutoEQView& v);
    ~AIAutoEQController() override;

private:
    ModEQProcessor& processor;
    AIAutoEQView& view;

    // Callbacks for view events
    void onAnalyzeClicked();
    void onSuggestClicked();
    void onTargetCurveChanged();
    void onSensitivityChanged();

    // Perform the actual analysis
    void performAnalysis(bool applyImmediately);

    // Timer callback for updating display
    void timerCallback() override;

    // Store the last analysis result
    AIAutoEQProcessor::AnalysisResult lastResult;
    bool hasResults = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AIAutoEQController)
};

}  // namespace tobanteAudio
