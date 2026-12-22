// femeter.cpp: a bar on a menu screen that fills up. See femeter.h.
#include "common/frontend/femeter.h"

#include "common/frontend/feelement.h"

// Whether a group of elements is a meter.
bool IsMeter(cFEGroup* group)
{
    if (!group->Find("METERBAR", true))
        return false;
    return true;
}

// Makes a bar as wide as its value.
void SetMeterBarValue(cFEElement* bar, float width, float value)
{
    if (value > 1.0f)
        value = 1.0f;
    bar->SetWidth((int)(value * width));
}

// Shows a value. The bar is a picture of a full meter, and a block covers what is not filled.
void SetMeterValue(cFEGroup* group, float value)
{
    if (value > 1.0f)
        value = 1.0f;
    else if (value < 0.0f)
        value = 0.0f;
    float width = group->Get("METERBAR", true)->mWidth;
    float x = group->Get("METERBAR", true)->mX;
    cFEElement* block = group->Get("METERBLOCK", true);
    int blockWidth = (int)width - (int)(value * width);
    block->SetWidth(blockWidth);
    block->SetX((int)x + ((int)width - blockWidth));
}

// Makes an upright bar as high as its value.
void SetMeterBarHeight(cFEElement* bar, float height, float value)
{
    bar->SetHeight((int)(value * height));
}

// The value a meter shows.
float GetMeterValue(cFEGroup* group)
{
    float width = group->Get("METERBAR", true)->mWidth;
    float blockWidth = group->Get("METERBLOCK", true)->mWidth;
    float filled = width - blockWidth;
    return filled / width;
}
