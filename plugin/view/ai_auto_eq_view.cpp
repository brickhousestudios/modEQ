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

#include "ai_auto_eq_view.h"

namespace tobanteAudio
{

AIAutoEQView::AIAutoEQView()
{
    // Title
    addAndMakeVisible(titleLabel);
    titleLabel.setText("AI AUTO-EQ", dontSendNotification);
    titleLabel.setFont(Font(24.0f, Font::bold));
    titleLabel.setJustificationType(Justification::centred);

    // Analyze button
    addAndMakeVisible(analyzeButton);
    analyzeButton.setButtonText("ANALYZE & APPLY");
    analyzeButton.setTooltip("Analyze audio and automatically apply EQ corrections");

    // Suggest button
    addAndMakeVisible(suggestButton);
    suggestButton.setButtonText("SUGGEST ONLY");
    suggestButton.setTooltip("Analyze and suggest corrections without applying");

    // Target curve selector
    addAndMakeVisible(targetCurveLabel);
    targetCurveLabel.setText("Target Curve:", dontSendNotification);
    targetCurveLabel.setJustificationType(Justification::right);
    targetCurveLabel.attachToComponent(&targetCurveCombo, true);

    addAndMakeVisible(targetCurveCombo);
    targetCurveCombo.addItem("Pink Noise (Reference)", TargetCurves::PinkNoise + 1);
    targetCurveCombo.addItem("Vocal", TargetCurves::Vocal + 1);
    targetCurveCombo.addItem("Master Mix", TargetCurves::MasterMix + 1);
    targetCurveCombo.addItem("Bass Heavy", TargetCurves::BassHeavy + 1);
    targetCurveCombo.addItem("Bright", TargetCurves::Bright + 1);
    targetCurveCombo.addItem("Warm", TargetCurves::Warm + 1);
    targetCurveCombo.setSelectedId(TargetCurves::PinkNoise + 1);
    targetCurveCombo.setTooltip("Select the target frequency response curve");

    // Sensitivity slider
    addAndMakeVisible(sensitivityLabel);
    sensitivityLabel.setText("Sensitivity:", dontSendNotification);
    sensitivityLabel.setJustificationType(Justification::right);
    sensitivityLabel.attachToComponent(&sensitivitySlider, true);

    addAndMakeVisible(sensitivitySlider);
    sensitivitySlider.setRange(0.0, 1.0, 0.01);
    sensitivitySlider.setValue(0.7);
    sensitivitySlider.setSliderStyle(Slider::LinearHorizontal);
    sensitivitySlider.setTextBoxStyle(Slider::TextBoxRight, false, 60, 20);
    sensitivitySlider.setTooltip("How aggressively to apply corrections (0 = gentle, 1 = full)");

    // Results display
    addAndMakeVisible(resultsLabel);
    resultsLabel.setText("Analysis Results:", dontSendNotification);
    resultsLabel.setJustificationType(Justification::topLeft);

    addAndMakeVisible(resultsDisplay);
    resultsDisplay.setMultiLine(true);
    resultsDisplay.setReadOnly(true);
    resultsDisplay.setScrollbarsShown(true);
    resultsDisplay.setCaretVisible(false);
    resultsDisplay.setText("Click ANALYZE to analyze your audio and get AI-powered EQ suggestions.\n\nThe AI will:\n"
                           "- Analyze frequency balance\n- Detect problem areas\n- Suggest intelligent corrections\n- "
                           "Apply to your 6 EQ bands\n\nChoose a target curve that matches your goal!");
}

void AIAutoEQView::paint(Graphics& g)
{
    // Background
    g.fillAll(Colour(34, 40, 49));  // Dark gray

    // Border
    g.setColour(Colour(255, 87, 34));  // Orange accent
    g.drawRect(getLocalBounds(), 2);

    // Section dividers
    g.setColour(Colour(45, 64, 89).brighter(0.3f));
    g.drawLine(10.0f, 200.0f, static_cast<float>(getWidth()) - 10.0f, 200.0f, 1.0f);
}

void AIAutoEQView::resized()
{
    auto bounds = getLocalBounds().reduced(20);

    // Title
    titleLabel.setBounds(bounds.removeFromTop(40));
    bounds.removeFromTop(10);

    // Buttons
    auto buttonArea = bounds.removeFromTop(50);
    auto button1    = buttonArea.removeFromLeft(buttonArea.getWidth() / 2).reduced(5);
    auto button2    = buttonArea.reduced(5);
    analyzeButton.setBounds(button1);
    suggestButton.setBounds(button2);

    bounds.removeFromTop(20);

    // Target curve combo
    auto comboArea = bounds.removeFromTop(30);
    comboArea.removeFromLeft(120);  // Space for label
    targetCurveCombo.setBounds(comboArea);

    bounds.removeFromTop(10);

    // Sensitivity slider
    auto sliderArea = bounds.removeFromTop(30);
    sliderArea.removeFromLeft(120);  // Space for label
    sensitivitySlider.setBounds(sliderArea);

    bounds.removeFromTop(20);

    // Results
    resultsLabel.setBounds(bounds.removeFromTop(25));
    bounds.removeFromTop(5);
    resultsDisplay.setBounds(bounds);
}

void AIAutoEQView::setResults(const String& results)
{
    resultsDisplay.setText(results);
}

void AIAutoEQView::setProcessing(bool isProcessing)
{
    processing = isProcessing;
    analyzeButton.setEnabled(!processing);
    suggestButton.setEnabled(!processing);
    targetCurveCombo.setEnabled(!processing);
    sensitivitySlider.setEnabled(!processing);

    if (processing)
    {
        analyzeButton.setButtonText("PROCESSING...");
        resultsDisplay.setText("Analyzing audio spectrum...\nCalculating corrections...\nPlease wait...");
    }
    else
    {
        analyzeButton.setButtonText("ANALYZE & APPLY");
    }
}

}  // namespace tobanteAudio
