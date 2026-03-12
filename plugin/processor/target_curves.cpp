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

#include "target_curves.h"

namespace tobanteAudio
{

std::vector<TargetCurves::FrequencyBand> TargetCurves::getCurve(CurveType type)
{
    switch (type)
    {
        case PinkNoise: return createPinkNoiseCurve();
        case Vocal: return createVocalCurve();
        case MasterMix: return createMasterMixCurve();
        case BassHeavy: return createBassHeavyCurve();
        case Bright: return createBrightCurve();
        case Warm: return createWarmCurve();
        case Custom: return createPinkNoiseCurve();  // Default to pink noise
        default: return createPinkNoiseCurve();
    }
}

String TargetCurves::getCurveName(CurveType type)
{
    switch (type)
    {
        case PinkNoise: return "Pink Noise";
        case Vocal: return "Vocal";
        case MasterMix: return "Master Mix";
        case BassHeavy: return "Bass Heavy";
        case Bright: return "Bright";
        case Warm: return "Warm";
        case Custom: return "Custom";
        default: return "Unknown";
    }
}

String TargetCurves::getCurveDescription(CurveType type)
{
    switch (type)
    {
        case PinkNoise: return "Flat perceived loudness - Reference standard";
        case Vocal: return "Enhanced presence and clarity for vocals";
        case MasterMix: return "Balanced full frequency range for mixing";
        case BassHeavy: return "Enhanced low-end for EDM and hip-hop";
        case Bright: return "Enhanced sparkle and air";
        case Warm: return "Smooth and musical character";
        case Custom: return "User-defined target curve";
        default: return "";
    }
}

float TargetCurves::getExpectedLevelAt(const std::vector<FrequencyBand>& curve, float frequency)
{
    if (curve.empty()) { return 0.0f; }

    // Find the two nearest bands and interpolate
    float result = 0.0f;
    float totalWeight = 0.0f;

    for (const auto& band : curve)
    {
        // Calculate distance on log scale (octaves)
        float octaveDistance = std::abs(std::log2(frequency / band.frequency));

        // Weight decreases with distance, influenced by bandwidth
        float weight = std::exp(-octaveDistance * octaveDistance / (band.bandwidth * band.bandwidth));

        result += band.targetDb * weight;
        totalWeight += weight;
    }

    return (totalWeight > 0.0f) ? (result / totalWeight) : 0.0f;
}

std::vector<TargetCurves::FrequencyBand> TargetCurves::createPinkNoiseCurve()
{
    // Pink noise: -3dB per octave from 20Hz baseline
    // This is perceived as "flat" by human hearing
    std::vector<FrequencyBand> curve;

    curve.push_back({30.0f, 0.0f, 1.0f});      // Sub bass reference
    curve.push_back({60.0f, -3.0f, 1.0f});     // Bass
    curve.push_back({120.0f, -6.0f, 1.0f});    // Low mids
    curve.push_back({250.0f, -9.0f, 1.0f});    // Mids
    curve.push_back({500.0f, -12.0f, 1.0f});   // Upper mids
    curve.push_back({1000.0f, -15.0f, 1.0f});  // Presence (1kHz reference)
    curve.push_back({2000.0f, -18.0f, 1.0f});  // Upper presence
    curve.push_back({4000.0f, -21.0f, 1.0f});  // Brilliance
    curve.push_back({8000.0f, -24.0f, 1.0f});  // High freq
    curve.push_back({16000.0f, -27.0f, 1.0f}); // Air

    return curve;
}

std::vector<TargetCurves::FrequencyBand> TargetCurves::createVocalCurve()
{
    // Vocal curve: rolled-off lows, boosted presence (2-5kHz), gentle highs
    std::vector<FrequencyBand> curve;

    curve.push_back({30.0f, -24.0f, 0.5f});    // Cut sub bass
    curve.push_back({60.0f, -18.0f, 0.8f});    // Cut bass
    curve.push_back({120.0f, -12.0f, 1.0f});   // Reduce low mids
    curve.push_back({250.0f, -6.0f, 1.0f});    // Slight cut
    curve.push_back({500.0f, -3.0f, 1.2f});    // Body
    curve.push_back({1000.0f, 0.0f, 1.5f});    // Clarity reference
    curve.push_back({2500.0f, +3.0f, 1.5f});   // Presence boost!
    curve.push_back({5000.0f, +2.0f, 1.5f});   // Intelligibility
    curve.push_back({8000.0f, -3.0f, 1.2f});   // De-ess region
    curve.push_back({12000.0f, -6.0f, 1.0f});  // Gentle roll-off
    curve.push_back({16000.0f, -9.0f, 0.8f});  // Air (gentle)

    return curve;
}

std::vector<TargetCurves::FrequencyBand> TargetCurves::createMasterMixCurve()
{
    // Master mix: balanced with slight warmth and presence
    std::vector<FrequencyBand> curve;

    curve.push_back({30.0f, -3.0f, 1.0f});     // Controlled sub
    curve.push_back({60.0f, -1.0f, 1.2f});     // Slight warmth
    curve.push_back({120.0f, -3.0f, 1.2f});    // Clean low mids
    curve.push_back({250.0f, -5.0f, 1.2f});    // Avoid mud
    curve.push_back({500.0f, -7.0f, 1.2f});    // Clarity
    curve.push_back({1000.0f, -9.0f, 1.5f});   // Reference
    curve.push_back({2000.0f, -10.0f, 1.5f});  // Slight presence
    curve.push_back({4000.0f, -12.0f, 1.5f});  // Definition
    curve.push_back({8000.0f, -15.0f, 1.2f});  // Sparkle
    curve.push_back({16000.0f, -18.0f, 1.0f}); // Air

    return curve;
}

std::vector<TargetCurves::FrequencyBand> TargetCurves::createBassHeavyCurve()
{
    // Bass heavy: boosted lows, scooped mids, controlled highs (EDM/Hip-hop)
    std::vector<FrequencyBand> curve;

    curve.push_back({30.0f, +3.0f, 1.5f});     // BOOSTED sub!
    curve.push_back({60.0f, +4.0f, 1.5f});     // BOOSTED bass!
    curve.push_back({120.0f, +1.0f, 1.2f});    // Punch
    curve.push_back({250.0f, -6.0f, 1.2f});    // Scoop mids
    curve.push_back({500.0f, -9.0f, 1.2f});    // More scoop
    curve.push_back({1000.0f, -12.0f, 1.5f});  // Deep scoop
    curve.push_back({2000.0f, -10.0f, 1.5f});  // Presence
    curve.push_back({4000.0f, -8.0f, 1.5f});   // Clarity
    curve.push_back({8000.0f, -12.0f, 1.2f});  // Controlled highs
    curve.push_back({16000.0f, -15.0f, 1.0f}); // Gentle air

    return curve;
}

std::vector<TargetCurves::FrequencyBand> TargetCurves::createBrightCurve()
{
    // Bright: enhanced upper mids and highs
    std::vector<FrequencyBand> curve;

    curve.push_back({30.0f, -6.0f, 1.0f});     // Reduce sub
    curve.push_back({60.0f, -4.0f, 1.0f});     // Reduce bass
    curve.push_back({120.0f, -3.0f, 1.0f});    // Clean lows
    curve.push_back({250.0f, -4.0f, 1.2f});    // Clear
    curve.push_back({500.0f, -6.0f, 1.2f});    // Mids
    curve.push_back({1000.0f, -8.0f, 1.5f});   // Reference
    curve.push_back({2000.0f, -6.0f, 1.5f});   // BOOST presence!
    curve.push_back({4000.0f, -4.0f, 1.5f});   // BOOST brilliance!
    curve.push_back({8000.0f, -2.0f, 1.5f});   // BOOST sparkle!
    curve.push_back({16000.0f, -3.0f, 1.5f});  // BOOST air!

    return curve;
}

std::vector<TargetCurves::FrequencyBand> TargetCurves::createWarmCurve()
{
    // Warm: enhanced low-mids, gentle presence, rolled-off highs
    std::vector<FrequencyBand> curve;

    curve.push_back({30.0f, 0.0f, 1.2f});      // Present sub
    curve.push_back({60.0f, +2.0f, 1.5f});     // Warm bass
    curve.push_back({120.0f, +3.0f, 1.5f});    // BOOST low-mids (warmth!)
    curve.push_back({250.0f, +1.0f, 1.5f});    // Body
    curve.push_back({500.0f, -2.0f, 1.2f});    // Smooth mids
    curve.push_back({1000.0f, -5.0f, 1.5f});   // Reference
    curve.push_back({2000.0f, -8.0f, 1.5f});   // Gentle presence
    curve.push_back({4000.0f, -11.0f, 1.2f});  // Smooth highs
    curve.push_back({8000.0f, -14.0f, 1.0f});  // Roll-off
    curve.push_back({16000.0f, -18.0f, 0.8f}); // Gentle air

    return curve;
}

}  // namespace tobanteAudio
