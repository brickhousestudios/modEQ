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
#include "../processor/target_curves.h"

namespace tobanteAudio
{
/**
 * @brief AI Auto-EQ control panel
 *
 * Provides controls for:
 * - Triggering auto-EQ analysis
 * - Selecting target curve
 * - Adjusting sensitivity
 * - Viewing results and suggestions
 */
class AIAutoEQView : public Component
{
public:
    AIAutoEQView();
    ~AIAutoEQView() override = default;

    void paint(Graphics& g) override;
    void resized() override;

    /**
     * @brief Update the results display
     */
    void setResults(const String& results);

    /**
     * @brief Show processing status
     */
    void setProcessing(bool isProcessing);

    // UI Controls
    TextButton analyzeButton{"ANALYZE & APPLY"};
    TextButton suggestButton{"SUGGEST ONLY"};

    ComboBox targetCurveCombo;
    Label targetCurveLabel;

    Slider sensitivitySlider;
    Label sensitivityLabel;

    Label resultsLabel;
    TextEditor resultsDisplay;

    Label titleLabel;

private:
    bool processing = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AIAutoEQView)
};

}  // namespace tobanteAudio
