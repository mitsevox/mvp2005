#ifndef GC_EXCEPTION_FLOATCOLOR_H
#define GC_EXCEPTION_FLOATCOLOR_H

// Inferred from the native color initializer and callers that pass four float channels.
class cFloatColor {
public:
    cFloatColor();

private:
    float mRed;
    float mGreen;
    float mBlue;
    float mAlpha;
};

#endif
