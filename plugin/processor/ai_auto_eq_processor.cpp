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

#include "ai_auto_eq_processor.h"
#include "equalizer_processor.h"

namespace tobanteAudio
{

AIAutoEQProcessor::AIAutoEQProcessor() {}

AIAutoEQProcessor::AnalysisResult AIAutoEQProcessor::analyzeAndSuggest(const float* inputSpectrum, int numBins,
                                                                        float sampleRate,
                                                                        TargetCurves::CurveType targetCurve)
{
    AnalysisResult result;

    // Convert input spectrum to vector
    std::vector<float> currentSpectrum(inputSpectrum, inputSpectrum + numBins);
    result.frequencySpectrum = currentSpectrum;

    // Generate frequency array for each bin
    std::vector<float> frequencies(numBins);
    for (int i = 0; i < numBins; ++i)
    {
        frequencies[i] = (sampleRate * static_cast<float>(i)) / static_cast<float>(numBins * 2);
    }

    // Get target curve
    auto targetCurveBands = TargetCurves::getCurve(targetCurve);

    // Generate target spectrum from curve
    std::vector<float> targetSpectrum(numBins);
    for (int i = 0; i < numBins; ++i)
    {
        float freq          = frequencies[i];
        float targetDb      = TargetCurves::getExpectedLevelAt(targetCurveBands, freq);
        targetSpectrum[i]   = Decibels::decibelsToGain(targetDb);
    }
    result.targetSpectrum = targetSpectrum;

    // Detect problems
    result.problemFrequencies = detectProblems(currentSpectrum, frequencies);

    // Calculate corrections needed
    std::vector<float> corrections(numBins);
    for (int i = 0; i < numBins; ++i)
    {
        // Convert to dB for comparison
        float currentDb = Decibels::gainToDecibels(currentSpectrum[i] + 0.00001f, -80.0f);
        float targetDb  = Decibels::gainToDecibels(targetSpectrum[i] + 0.00001f, -80.0f);

        // Calculate needed correction (with sensitivity scaling)
        corrections[i] = (targetDb - currentDb) * sensitivity;
    }

    // Smooth corrections to avoid harsh changes
    smoothCorrections(corrections);

    // Map corrections to 6 EQ bands
    result.suggestions = mapToBands(corrections, frequencies);

    // Calculate overall balance
    result.overallBalance = calculateBalance(currentSpectrum, targetSpectrum);

    // Generate summary
    result.summary = "Analyzed " + String(numBins) + " frequency bins. ";
    result.summary += "Target: " + TargetCurves::getCurveName(targetCurve) + ". ";
    result.summary += "Balance: " + String(int(result.overallBalance * 100)) + "%. ";
    result.summary += String(result.suggestions.size()) + " corrections suggested.";

    return result;
}

void AIAutoEQProcessor::applySuggestions(const std::vector<EQSuggestion>& suggestions, EqualizerProcessor* equalizer,
                                         float strength)
{
    if (equalizer == nullptr) { return; }

    for (const auto& suggestion : suggestions)
    {
        if (suggestion.bandIndex < 0 || suggestion.bandIndex >= 6) { continue; }

        auto* band = equalizer->getBand(suggestion.bandIndex);
        if (band == nullptr) { continue; }

        // Apply with strength multiplier
        float targetFreq = suggestion.frequencyHz;
        float targetGain = Decibels::decibelsToGain(suggestion.gainDb * strength);
        float targetQ    = suggestion.quality;

        // Set the parameters via ValueTree state
        auto& state = equalizer->state;

        state.getParameter(equalizer->getFrequencyParamID(suggestion.bandIndex))
            ->setValueNotifyingHost(state.getParameterRange(equalizer->getFrequencyParamID(suggestion.bandIndex))
                                        .convertTo0to1(targetFreq));

        state.getParameter(equalizer->getGainParamID(suggestion.bandIndex))
            ->setValueNotifyingHost(
                state.getParameterRange(equalizer->getGainParamID(suggestion.bandIndex)).convertTo0to1(targetGain));

        state.getParameter(equalizer->getQualityParamID(suggestion.bandIndex))
            ->setValueNotifyingHost(
                state.getParameterRange(equalizer->getQualityParamID(suggestion.bandIndex)).convertTo0to1(targetQ));

        state.getParameter(equalizer->getTypeParamID(suggestion.bandIndex))
            ->setValueNotifyingHost(state.getParameterRange(equalizer->getTypeParamID(suggestion.bandIndex))
                                        .convertTo0to1(static_cast<float>(suggestion.filterType)));

        // Enable the band
        state.getParameter(equalizer->getActiveParamID(suggestion.bandIndex))->setValueNotifyingHost(1.0f);
    }
}

std::vector<float> AIAutoEQProcessor::detectProblems(const std::vector<float>& spectrum,
                                                     const std::vector<float>& frequencies)
{
    std::vector<float> problems;

    // Find resonant peaks (local maxima that are significantly louder than neighbors)
    for (size_t i = 5; i < spectrum.size() - 5; ++i)
    {
        float current = spectrum[i];
        float avgNeighbors =
            (spectrum[i - 5] + spectrum[i - 3] + spectrum[i - 1] + spectrum[i + 1] + spectrum[i + 3] + spectrum[i + 5]) /
            6.0f;

        // If this bin is 6dB+ louder than neighbors, it's a problem
        if (current > avgNeighbors * 2.0f)  // 2x = ~6dB
        {
            problems.push_back(frequencies[i]);
        }
    }

    return problems;
}

std::vector<AIAutoEQProcessor::EQSuggestion> AIAutoEQProcessor::mapToBands(const std::vector<float>& corrections,
                                                                            const std::vector<float>& frequencies)
{
    std::vector<EQSuggestion> suggestions;

    // Define 6 frequency regions for the 6 bands
    // These are based on common EQ practices
    struct Region
    {
        float minFreq;
        float maxFreq;
        float centerFreq;
        String name;
    };

    std::vector<Region> regions = {
        {20.0f, 80.0f, 50.0f, "Sub Bass"},       // Band 0: Sub/Bass (HPF or Low Shelf)
        {80.0f, 250.0f, 140.0f, "Bass"},         // Band 1: Bass (Low Shelf or Peak)
        {250.0f, 800.0f, 450.0f, "Low Mids"},    // Band 2: Low Mids (Peak or Band Pass)
        {800.0f, 3000.0f, 1500.0f, "Mids"},      // Band 3: Mids/Presence (Peak)
        {3000.0f, 8000.0f, 5000.0f, "Highs"},    // Band 4: Highs (Peak or High Shelf)
        {8000.0f, 20000.0f, 12000.0f, "Air"}     // Band 5: Air (High Shelf or LPF)
    };

    // For each region, find the average correction needed
    for (size_t bandIdx = 0; bandIdx < regions.size(); ++bandIdx)
    {
        const auto& region = regions[bandIdx];

        float totalCorrection = 0.0f;
        int count             = 0;
        float weightedFreq    = 0.0f;
        float maxAbsCorrection = 0.0f;

        for (size_t i = 0; i < corrections.size(); ++i)
        {
            float freq = frequencies[i];
            if (freq >= region.minFreq && freq <= region.maxFreq)
            {
                float correction = corrections[i];
                totalCorrection += correction;
                weightedFreq += freq * std::abs(correction);
                maxAbsCorrection = std::max(maxAbsCorrection, std::abs(correction));
                count++;
            }
        }

        if (count > 0 && std::abs(totalCorrection) > 0.5f)  // Only suggest if correction > 0.5dB
        {
            float avgCorrection = totalCorrection / static_cast<float>(count);

            // Weight the frequency toward problem areas
            float targetFreq = (maxAbsCorrection > 0.0f) ? (weightedFreq / (maxAbsCorrection * count)) : region.centerFreq;

            // Clamp to region bounds
            targetFreq = jlimit(region.minFreq, region.maxFreq, targetFreq);

            EQSuggestion suggestion;
            suggestion.bandIndex  = static_cast<int>(bandIdx);
            suggestion.frequencyHz = targetFreq;
            suggestion.gainDb     = avgCorrection;
            suggestion.filterType = calculateBestFilterType(targetFreq, avgCorrection);
            suggestion.quality    = calculateOptimalQ(targetFreq, avgCorrection, corrections);
            suggestion.reasoning  = generateReasoning(targetFreq, avgCorrection, suggestion.filterType);
            suggestion.confidence = jlimit(0.0f, 1.0f, std::abs(avgCorrection) / 12.0f);  // Max confidence at 12dB

            suggestions.push_back(suggestion);
        }
    }

    return suggestions;
}

int AIAutoEQProcessor::calculateBestFilterType(float frequency, float correctionDb)
{
    // Very low frequencies: use HPF for cuts, Low Shelf for boosts
    if (frequency < 100.0f)
    {
        return (correctionDb < 0) ? EqualizerProcessor::HighPass : EqualizerProcessor::LowShelf;
    }
    // Low frequencies: prefer Low Shelf
    else if (frequency < 300.0f)
    {
        return EqualizerProcessor::LowShelf;
    }
    // Very high frequencies: use LPF for cuts, High Shelf for boosts
    else if (frequency > 10000.0f)
    {
        return (correctionDb < 0) ? EqualizerProcessor::LowPass : EqualizerProcessor::HighShelf;
    }
    // High frequencies: prefer High Shelf
    else if (frequency > 5000.0f)
    {
        return EqualizerProcessor::HighShelf;
    }
    // Mid frequencies: use Peak for surgical corrections
    else
    {
        return EqualizerProcessor::Peak;
    }
}

float AIAutoEQProcessor::calculateOptimalQ(float frequency, float correctionDb, const std::vector<float>& spectrum)
{
    // Narrow Q for surgical cuts (resonances)
    // Wide Q for broad tonal shaping

    if (std::abs(correctionDb) > 6.0f)
    {
        // Large correction: narrow Q (surgical)
        return 3.0f;
    }
    else if (std::abs(correctionDb) > 3.0f)
    {
        // Medium correction: moderate Q
        return 1.5f;
    }
    else
    {
        // Small correction: wide Q (musical)
        return 0.7f;
    }
}

void AIAutoEQProcessor::smoothCorrections(std::vector<float>& corrections)
{
    if (corrections.size() < 3) { return; }

    // Simple moving average to smooth harsh transitions
    std::vector<float> smoothed(corrections.size());

    // Apply 5-point moving average
    for (size_t i = 0; i < corrections.size(); ++i)
    {
        float sum   = 0.0f;
        int count   = 0;
        int window  = 2;  // Look 2 bins on each side

        for (int offset = -window; offset <= window; ++offset)
        {
            int idx = static_cast<int>(i) + offset;
            if (idx >= 0 && idx < static_cast<int>(corrections.size()))
            {
                sum += corrections[idx];
                count++;
            }
        }

        smoothed[i] = sum / static_cast<float>(count);
    }

    corrections = smoothed;
}

float AIAutoEQProcessor::calculateBalance(const std::vector<float>& spectrum, const std::vector<float>& target)
{
    if (spectrum.size() != target.size() || spectrum.empty()) { return 0.0f; }

    // Calculate RMS error between current and target
    float sumSquaredError = 0.0f;
    float sumTarget       = 0.0f;

    for (size_t i = 0; i < spectrum.size(); ++i)
    {
        float error = spectrum[i] - target[i];
        sumSquaredError += error * error;
        sumTarget += target[i] * target[i];
    }

    if (sumTarget == 0.0f) { return 0.0f; }

    // Convert to a 0-1 score (1 = perfect match)
    float rmsError = std::sqrt(sumSquaredError / static_cast<float>(spectrum.size()));
    float rmsTarget = std::sqrt(sumTarget / static_cast<float>(spectrum.size()));

    float balance = 1.0f - jlimit(0.0f, 1.0f, rmsError / (rmsTarget + 0.001f));

    return balance;
}

String AIAutoEQProcessor::generateReasoning(float frequency, float correctionDb, int filterType)
{
    String reason;

    // Frequency region description
    if (frequency < 80.0f)
        reason += "Sub-bass region: ";
    else if (frequency < 250.0f)
        reason += "Bass region: ";
    else if (frequency < 800.0f)
        reason += "Low-mid region: ";
    else if (frequency < 3000.0f)
        reason += "Mid/presence region: ";
    else if (frequency < 8000.0f)
        reason += "High frequency region: ";
    else
        reason += "Air region: ";

    // Correction type
    if (correctionDb > 3.0f)
        reason += "Significant boost needed";
    else if (correctionDb > 0.5f)
        reason += "Gentle boost needed";
    else if (correctionDb < -3.0f)
        reason += "Significant cut needed";
    else
        reason += "Gentle cut needed";

    // Musical reasoning
    if (frequency < 100.0f && correctionDb < 0)
        reason += " (reducing muddiness)";
    else if (frequency > 2000.0f && frequency < 5000.0f && correctionDb > 0)
        reason += " (enhancing presence)";
    else if (frequency > 8000.0f && correctionDb > 0)
        reason += " (adding air and sparkle)";
    else if (frequency > 2000.0f && frequency < 4000.0f && correctionDb < 0)
        reason += " (reducing harshness)";
    else if (frequency > 200.0f && frequency < 500.0f && correctionDb < 0)
        reason += " (clearing muddiness)";

    return reason;
}

}  // namespace tobanteAudio
