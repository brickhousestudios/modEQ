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
#include "target_curves.h"

namespace tobanteAudio
{

// Forward declaration
class EqualizerProcessor;

/**
 * @brief AI-powered auto-EQ processor that analyzes audio and suggests/applies EQ corrections
 *
 * This processor:
 * - Collects and analyzes audio spectrum data
 * - Compares against target curves (pink noise, vocal, master mix, etc.)
 * - Calculates optimal EQ band adjustments
 * - Can operate in real-time or snapshot mode
 */
class AIAutoEQProcessor
{
public:
    /**
     * @brief Operating mode for auto-EQ
     */
    enum Mode
    {
        Snapshot,   // Analyze current audio and apply once
        Adaptive,   // Continuously adjust based on incoming audio
        Suggest     // Calculate suggestions but don't apply automatically
    };

    /**
     * @brief Analysis result with suggested corrections
     */
    struct EQSuggestion
    {
        int bandIndex;              // Which EQ band (0-5)
        float frequencyHz;          // Suggested center frequency
        float gainDb;               // Suggested gain adjustment
        float quality;              // Suggested Q factor
        int filterType;             // Suggested filter type
        String reasoning;           // Why this adjustment was suggested
        float confidence;           // 0.0-1.0, how confident the AI is
    };

    /**
     * @brief Analysis results
     */
    struct AnalysisResult
    {
        std::vector<EQSuggestion> suggestions;
        std::vector<float> frequencySpectrum;    // Current spectrum
        std::vector<float> targetSpectrum;       // Target spectrum
        std::vector<float> problemFrequencies;   // Detected problem areas
        float overallBalance;                    // 0.0-1.0, how balanced the audio is
        String summary;                          // Human-readable summary
    };

    AIAutoEQProcessor();
    ~AIAutoEQProcessor() = default;

    /**
     * @brief Analyze audio and generate EQ suggestions
     * @param inputSpectrum Current audio frequency spectrum
     * @param numBins Number of frequency bins
     * @param sampleRate Audio sample rate
     * @param targetCurve Which target curve to use
     * @return Analysis results with suggestions
     */
    AnalysisResult analyzeAndSuggest(const float* inputSpectrum, int numBins, float sampleRate,
                                     TargetCurves::CurveType targetCurve);

    /**
     * @brief Apply suggestions to an equalizer processor
     * @param suggestions The suggestions to apply
     * @param equalizer The equalizer to modify
     * @param strength 0.0-1.0, how aggressively to apply corrections
     */
    void applySuggestions(const std::vector<EQSuggestion>& suggestions, EqualizerProcessor* equalizer,
                          float strength = 1.0f);

    /**
     * @brief Set the current operating mode
     */
    void setMode(Mode newMode) { mode = newMode; }

    /**
     * @brief Get the current operating mode
     */
    Mode getMode() const { return mode; }

    /**
     * @brief Set the target curve type
     */
    void setTargetCurve(TargetCurves::CurveType curve) { targetCurveType = curve; }

    /**
     * @brief Get the current target curve type
     */
    TargetCurves::CurveType getTargetCurve() const { return targetCurveType; }

    /**
     * @brief Enable/disable the auto-EQ processor
     */
    void setEnabled(bool shouldBeEnabled) { enabled = shouldBeEnabled; }

    /**
     * @brief Check if auto-EQ is enabled
     */
    bool isEnabled() const { return enabled; }

    /**
     * @brief Set sensitivity (how aggressively to correct)
     * @param value 0.0-1.0
     */
    void setSensitivity(float value) { sensitivity = jlimit(0.0f, 1.0f, value); }

    /**
     * @brief Get current sensitivity
     */
    float getSensitivity() const { return sensitivity; }

private:
    Mode mode = Snapshot;
    TargetCurves::CurveType targetCurveType = TargetCurves::PinkNoise;
    bool enabled = false;
    float sensitivity = 0.7f;  // Default moderate sensitivity

    /**
     * @brief Convert FFT spectrum to EQ suggestions
     */
    std::vector<EQSuggestion> calculateCorrections(const std::vector<float>& currentSpectrum,
                                                   const std::vector<float>& targetSpectrum,
                                                   const std::vector<float>& frequencies);

    /**
     * @brief Detect problematic frequencies (resonances, harsh peaks, muddiness)
     */
    std::vector<float> detectProblems(const std::vector<float>& spectrum, const std::vector<float>& frequencies);

    /**
     * @brief Map frequency corrections to available 6 EQ bands intelligently
     */
    std::vector<EQSuggestion> mapToBands(const std::vector<float>& corrections, const std::vector<float>& frequencies);

    /**
     * @brief Calculate optimal filter type for a given frequency and correction
     */
    int calculateBestFilterType(float frequency, float correctionDb);

    /**
     * @brief Calculate appropriate Q factor based on correction needs
     */
    float calculateOptimalQ(float frequency, float correctionDb, const std::vector<float>& spectrum);

    /**
     * @brief Smooth corrections to avoid harsh adjustments
     */
    void smoothCorrections(std::vector<float>& corrections);

    /**
     * @brief Calculate overall spectral balance score
     */
    float calculateBalance(const std::vector<float>& spectrum, const std::vector<float>& target);

    /**
     * @brief Generate human-readable reasoning for a suggestion
     */
    String generateReasoning(float frequency, float correctionDb, int filterType);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AIAutoEQProcessor)
};

}  // namespace tobanteAudio
