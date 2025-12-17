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

namespace tobanteAudio
{
/**
 * @brief AI Auto-EQ target curves for different audio sources and genres
 */
class TargetCurves
{
public:
    enum CurveType
    {
        PinkNoise = 0,      // Flat perceived loudness (reference standard)
        Vocal,              // Vocal presence with clarity
        MasterMix,          // Balanced full mix
        BassHeavy,          // EDM/Hip-hop style
        Bright,             // Sparkle and air
        Warm,               // Smooth and musical
        Custom,             // User-defined
        NumCurveTypes
    };

    struct FrequencyBand
    {
        float frequency;    // Center frequency in Hz
        float targetDb;     // Target level in dB relative to reference
        float bandwidth;    // Width of the band in octaves
    };

    /**
     * @brief Get the target curve for a specific type
     * @param type The curve type to retrieve
     * @return Vector of frequency bands defining the target curve
     */
    static std::vector<FrequencyBand> getCurve(CurveType type);

    /**
     * @brief Get curve name as string
     */
    static String getCurveName(CurveType type);

    /**
     * @brief Get curve description
     */
    static String getCurveDescription(CurveType type);

    /**
     * @brief Calculate expected dB level at a specific frequency for a curve
     * @param curve The frequency bands defining the curve
     * @param frequency The frequency to evaluate in Hz
     * @return Expected dB level
     */
    static float getExpectedLevelAt(const std::vector<FrequencyBand>& curve, float frequency);

private:
    // Pink noise curve: -3dB per octave roll-off (perceived as "flat")
    static std::vector<FrequencyBand> createPinkNoiseCurve();

    // Vocal curve: presence boost, high-pass below 80Hz, gentle roll-off above 12kHz
    static std::vector<FrequencyBand> createVocalCurve();

    // Master mix: slight low-end warmth, presence, gentle high-end roll-off
    static std::vector<FrequencyBand> createMasterMixCurve();

    // Bass heavy: boosted lows, scooped mids, controlled highs
    static std::vector<FrequencyBand> createBassHeavyCurve();

    // Bright: enhanced presence and air bands
    static std::vector<FrequencyBand> createBrightCurve();

    // Warm: enhanced low-mids, gentle presence, rolled-off highs
    static std::vector<FrequencyBand> createWarmCurve();
};

}  // namespace tobanteAudio
