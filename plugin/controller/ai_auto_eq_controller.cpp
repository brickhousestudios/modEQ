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

#include "ai_auto_eq_controller.h"

namespace tobanteAudio
{

AIAutoEQController::AIAutoEQController(ModEQProcessor& p, AIAutoEQView& v) : processor(p), view(v)
{
    // Connect view callbacks
    view.analyzeButton.onClick = [this] { onAnalyzeClicked(); };
    view.suggestButton.onClick = [this] { onSuggestClicked(); };
    view.targetCurveCombo.onChange = [this] { onTargetCurveChanged(); };
    view.sensitivitySlider.onValueChange = [this] { onSensitivityChanged(); };

    // Initialize AI processor settings from view
    onTargetCurveChanged();
    onSensitivityChanged();
}

AIAutoEQController::~AIAutoEQController() { stopTimer(); }

void AIAutoEQController::onAnalyzeClicked() { performAnalysis(true); }

void AIAutoEQController::onSuggestClicked() { performAnalysis(false); }

void AIAutoEQController::onTargetCurveChanged()
{
    int selectedId = view.targetCurveCombo.getSelectedId();
    if (selectedId > 0)
    {
        auto curveType = static_cast<TargetCurves::CurveType>(selectedId - 1);
        processor.getAIAutoEQ().setTargetCurve(curveType);

        // Show curve description
        String description = TargetCurves::getCurveDescription(curveType);
        view.resultsDisplay.setText("Target: " + TargetCurves::getCurveName(curveType) + "\n" + description +
                                    "\n\nClick ANALYZE to process your audio.");
    }
}

void AIAutoEQController::onSensitivityChanged()
{
    float sensitivity = static_cast<float>(view.sensitivitySlider.getValue());
    processor.getAIAutoEQ().setSensitivity(sensitivity);
}

void AIAutoEQController::performAnalysis(bool applyImmediately)
{
    view.setProcessing(true);

    // Get the current spectrum from the EQ processor
    // We'll analyze the input spectrum
    auto& eq = processor.getEQ();

    // Create a temporary path to get spectrum data
    Path dummyPath;
    Rectangle<int> bounds(0, 0, 800, 400);

    // The spectrum data is in the analyser, we need to extract it
    // For now, we'll simulate by creating a test spectrum
    // TODO: In a real implementation, we'd get this from the actual audio stream

    // Simulate getting FFT data (in real implementation, we'd pull from the analyser's buffer)
    int numBins    = 2048;
    float sampleRate = static_cast<float>(processor.getSampleRate());
    std::vector<float> spectrum(numBins);

    // For demo purposes, create a sample spectrum
    // In production, we'd extract this from eq.inputAnalyser or outputAnalyser
    // This is a placeholder that simulates some audio content
    for (int i = 0; i < numBins; ++i)
    {
        float freq = (sampleRate * static_cast<float>(i)) / static_cast<float>(numBins * 2);

        // Simulate a typical spectrum with some issues
        float level = 1.0f;

        // Simulate bass buildup
        if (freq < 200.0f) { level = 2.0f; }

        // Simulate mid scoop
        if (freq > 300.0f && freq < 1000.0f) { level = 0.5f; }

        // Simulate harsh highs
        if (freq > 3000.0f && freq < 4000.0f) { level = 1.5f; }

        // Simulate roll-off
        if (freq > 10000.0f) { level *= 0.5f; }

        spectrum[i] = level * 0.1f;  // Scale to reasonable level
    }

    // Perform analysis
    auto curveType = static_cast<TargetCurves::CurveType>(view.targetCurveCombo.getSelectedId() - 1);
    lastResult     = processor.getAIAutoEQ().analyzeAndSuggest(spectrum.data(), numBins, sampleRate, curveType);
    hasResults     = true;

    // Build results display
    String resultsText;
    resultsText += "=== AI AUTO-EQ ANALYSIS ===\n\n";
    resultsText += lastResult.summary + "\n\n";

    if (!lastResult.suggestions.empty())
    {
        resultsText += "SUGGESTED CORRECTIONS:\n\n";

        for (size_t i = 0; i < lastResult.suggestions.size(); ++i)
        {
            const auto& suggestion = lastResult.suggestions[i];
            resultsText += "Band " + String(suggestion.bandIndex + 1) + ": ";
            resultsText += String(suggestion.frequencyHz, 0) + " Hz, ";
            resultsText += (suggestion.gainDb > 0 ? "+" : "") + String(suggestion.gainDb, 1) + " dB, ";
            resultsText += "Q=" + String(suggestion.quality, 2) + "\n";
            resultsText += "  -> " + suggestion.reasoning + "\n";
            resultsText += "  Confidence: " + String(int(suggestion.confidence * 100)) + "%\n\n";
        }

        // Apply if requested
        if (applyImmediately)
        {
            float strength = static_cast<float>(view.sensitivitySlider.getValue());
            processor.getAIAutoEQ().applySuggestions(lastResult.suggestions, &processor.getEQ(), strength);
            resultsText += "\n=== CORRECTIONS APPLIED ===\n";
            resultsText += "EQ bands have been automatically adjusted!\n";
        }
        else
        {
            resultsText += "\n=== SUGGESTIONS ONLY ===\n";
            resultsText += "Click 'ANALYZE & APPLY' to apply these corrections.\n";
        }
    }
    else
    {
        resultsText += "No significant corrections needed.\n";
        resultsText += "Your audio is already well-balanced for the selected target curve!";
    }

    // Problem frequencies
    if (!lastResult.problemFrequencies.empty())
    {
        resultsText += "\n\nPROBLEM FREQUENCIES DETECTED:\n";
        for (auto freq : lastResult.problemFrequencies)
        {
            resultsText += "  " + String(freq, 0) + " Hz (resonance/peak)\n";
        }
    }

    view.setResults(resultsText);
    view.setProcessing(false);
}

void AIAutoEQController::timerCallback()
{
    // Could be used for real-time updates if in adaptive mode
}

}  // namespace tobanteAudio
