// libeaglSNz.a(irradiance.o) in the FIFA 2005 and UEFA CL 04-05 maps.
// The GoldenEye and Medal of Honor maps place InitByHarmonics before the constructor and
// UpdateByDirectionalLight after Clear. The target edges are provisional. Before the first
// light method is a render-data setup routine, and after the last is DrawArray::SetUpGeoPrim.
#include "eagl/irradiance.h"

using namespace EAGL;

// Imports the three channels of the environment's spherical harmonic coefficients.
void Irradiance::InitByHarmonics(float* harmonics)
{
    for (int i = 0; i < 3; ++i) {
        mChannels[0][i] = harmonics[i];
        mChannels[1][i] = harmonics[3 + i];
        mChannels[2][i] = -harmonics[3 + i];
        mChannels[3][i] = harmonics[6 + i];
        mChannels[4][i] = harmonics[9 + i];
        mChannels[5][i] = harmonics[12 + i];
        mChannels[6][i] = harmonics[15 + i];
        mChannels[7][i] = harmonics[18 + i];
        mChannels[8][i] = harmonics[21 + i];
        mChannels[9][i] = harmonics[24 + i];
    }
    for (int i = 9; i >= 0; --i)
        mCoefficients[i].w = 0.0f;
}

// Projects a sample into the degree-two spherical harmonic basis and accumulates its light.
void Irradiance::UpdateCoeffs(COORD4 colour, float weight, float x, float y, float z)
{
    const float c1 = 0.429043f;
    const float c2 = 0.511664f;
    const float c3 = 0.743125f;
    const float c4 = 0.886227f;
    const float c5 = 0.247708f;
    const float zHarmonic = 3.0f * z * z - 1.0f;
    const float xyHarmonic = x * x - y * y;
    const float channels[4] = {colour.x, colour.y, colour.z, colour.w};
    for (int i = 0; i < 4; ++i) {
        float channel = channels[i];
        float harmonics[9];
        harmonics[0] = channel * 0.282095f * weight;
        harmonics[1] = channel * (y * 0.488603f) * weight;
        harmonics[2] = channel * (z * 0.488603f) * weight;
        harmonics[3] = channel * (x * 0.488603f) * weight;
        harmonics[4] = channel * ((x * 1.092548f) * y) * weight;
        harmonics[5] = channel * ((y * 1.092548f) * z) * weight;
        harmonics[6] = channel * (zHarmonic * 0.315392f) * weight;
        harmonics[7] = channel * ((x * 1.092548f) * z) * weight;
        harmonics[8] = channel * (xyHarmonic * 0.546274f) * weight;
        mChannels[0][i] += c4 * harmonics[0] - c5 * harmonics[6];
        mChannels[1][i] += c1 * harmonics[8];
        mChannels[2][i] -= c1 * harmonics[8];
        mChannels[3][i] += c3 * harmonics[6];
        mChannels[4][i] += (c1 + c1) * harmonics[4];
        mChannels[5][i] += (c1 + c1) * harmonics[7];
        mChannels[6][i] += c1 * harmonics[5];
        mChannels[7][i] += (c2 + c2) * harmonics[3];
        mChannels[8][i] += (c2 + c2) * harmonics[1];
        mChannels[9][i] += (c2 + c2) * harmonics[2];
    }
}

// Blends a weighted and colour-tinted set of coefficients into the current light.
void Irradiance::AddScaled(const Irradiance& source, Colour colour, float weight)
{
    float r = (colour.c >> 16) & 0xFF;
    float g = (colour.c >> 8) & 0xFF;
    float b = colour.c & 0xFF;
    float a = colour.c >> 24;
    for (int i = 0; i < 10; ++i) {
        mCoefficients[i].x += source.mCoefficients[i].x * weight * r / 255.0f;
        mCoefficients[i].y += source.mCoefficients[i].y * weight * g / 255.0f;
        mCoefficients[i].z += source.mCoefficients[i].z * weight * b / 255.0f;
        mCoefficients[i].w += source.mCoefficients[i].w * weight * a / 255.0f;
    }
}

// Starts with no contribution from any light.
Irradiance::Irradiance() {
    Clear();
}

// Resets all irradiance coefficients to zero.
void Irradiance::Clear() {
    for (int i = 0; i < 10; ++i) {
        mCoefficients[i].x = mCoefficients[i].y = mCoefficients[i].z =
            mCoefficients[i].w = 0.0f;
    }
}

// Adds a directional light and subtracts a weaker contribution from the opposite direction.
void Irradiance::UpdateByDirectionalLight(COORD4 direction, COORD4 colour)
{
    float weight = 1.0f;
    float x = direction.x;
    float y = direction.y;
    float z = direction.z;
    UpdateCoeffs(colour, weight, x, y, z);
    const float attenuation = 20.0f;
    colour.x = -colour.x / attenuation;
    colour.y = -colour.y / attenuation;
    colour.z = -colour.z / attenuation;
    colour.w = -colour.w / attenuation;
    UpdateCoeffs(colour, weight, -x, -y, -z);
}
