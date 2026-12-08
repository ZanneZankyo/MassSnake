#pragma once
#include "Renderer/Primitive.h"
#include "Renderer/RHI/RHIBuffer.h"

class FirstTriangle
{
public:
    FirstTriangle();
    void Render();
private:
    Primitive Triangle;
};
