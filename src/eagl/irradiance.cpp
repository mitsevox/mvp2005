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

// Adds one sample of light, of the given weight, from the direction (x, y, z). The sample's nine
// spherical harmonic coefficients come first, up to the squares of x, y and z; the second half turns
// them into those of the quadratic.
void Irradiance::UpdateCoeffs(COORD4 colour, float weight, float x, float y, float z)
{
    float c1 = 0.429043f, c2 = 0.511664f, c3 = 0.743125f, c4 = 0.886227f, c5 = 0.247708f;
    const float* channels = &colour.x;
    for (int i = 0; i < 4; ++i) {
        float coeffs[9];
        float c = 0.282095f;
        coeffs[0] = channels[i] * c * weight;
        c = 0.488603f;
        coeffs[1] = channels[i] * (c * y) * weight;
        coeffs[2] = channels[i] * (c * z) * weight;
        coeffs[3] = channels[i] * (c * x) * weight;
        c = 1.092548f;
        coeffs[4] = channels[i] * (c * x * y) * weight;
        coeffs[5] = channels[i] * (c * y * z) * weight;
        coeffs[7] = channels[i] * (c * x * z) * weight;
        c = 0.315392f;
        coeffs[6] = channels[i] * (c * (3.0f * z * z - 1.0f)) * weight;
        c = 0.546274f;
        coeffs[8] = channels[i] * (c * (x * x - y * y)) * weight;
        mChannels[0][i] += c4 * coeffs[0] - c5 * coeffs[6];
        mChannels[1][i] += c1 * coeffs[8];
        mChannels[2][i] -= c1 * coeffs[8];
        mChannels[3][i] += c3 * coeffs[6];
        mChannels[4][i] += 2.0f * c1 * coeffs[4];
        mChannels[5][i] += 2.0f * c1 * coeffs[7];
        mChannels[6][i] += c1 * coeffs[5];
        mChannels[7][i] += 2.0f * c2 * coeffs[3];
        mChannels[8][i] += 2.0f * c2 * coeffs[1];
        mChannels[9][i] += 2.0f * c2 * coeffs[2];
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

// Turns the light with the rotation part of transform. The coefficients are those of a quadratic
// in the surface normal, so each new one is what the old quadratic gives when the turned axes are
// put in for x, y and z. The constant term is the same from every direction, so turning the light
// leaves it as it is.
void Irradiance::Rotate(Transform transform)
{
    float m00 = transform.m.m44[0][0];
    float m01 = transform.m.m44[0][1];
    float m02 = transform.m.m44[0][2];
    float m10 = transform.m.m44[1][0];
    float m11 = transform.m.m44[1][1];
    float m12 = transform.m.m44[1][2];
    float m20 = transform.m.m44[2][0];
    float m21 = transform.m.m44[2][1];
    float m22 = transform.m.m44[2][2];
    for (int i = 0; i < 4; ++i) {
        float constant = mChannels[0][i];
        float xx = mChannels[1][i];
        float yy = mChannels[2][i];
        float zz = mChannels[3][i];
        float xy = mChannels[4][i];
        float xz = mChannels[5][i];
        float yz = mChannels[6][i];
        float x = mChannels[7][i];
        float y = mChannels[8][i];
        float z = mChannels[9][i];
        mChannels[0][i] = constant;
        mChannels[1][i] = yy * m01 * m01 + zz * m02 * m02 + xy * m00 * m01 + xx * m00 * m00 +
            yz * m01 * m02 + xz * m00 * m02;
        mChannels[2][i] = yz * m11 * m12 + xz * m10 * m12 + yy * m11 * m11 + zz * m12 * m12 +
            xx * m10 * m10 + xy * m10 * m11;
        mChannels[3][i] = zz * m22 * m22 + xz * m20 * m22 + xy * m20 * m21 + yy * m21 * m21 +
            xx * m20 * m20 + yz * m21 * m22;
        mChannels[4][i] = xy * m10 * m01 + 2.0f * yy * m01 * m11 + xz * m00 * m12 +
            2.0f * zz * m02 * m12 + yz * m11 * m02 + yz * m01 * m12 + xz * m10 * m02 +
            xy * m00 * m11 + 2.0f * xx * m00 * m10;
        mChannels[5][i] = xy * m20 * m01 + yz * m21 * m02 + xy * m00 * m21 + xz * m00 * m22 +
            2.0f * xx * m00 * m20 + 2.0f * yy * m01 * m21 + 2.0f * zz * m02 * m22 + xz * m20 * m02 +
            yz * m01 * m22;
        mChannels[6][i] = 2.0f * xx * m10 * m20 + xy * m10 * m21 + xz * m20 * m12 +
            2.0f * zz * m12 * m22 + yz * m21 * m12 + xz * m10 * m22 + yz * m11 * m22 +
            xy * m20 * m11 + 2.0f * yy * m11 * m21;
        mChannels[7][i] = z * m02 + y * m01 + x * m00;
        mChannels[8][i] = x * m10 + z * m12 + y * m11;
        mChannels[9][i] = z * m22 + y * m21 + x * m20;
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
