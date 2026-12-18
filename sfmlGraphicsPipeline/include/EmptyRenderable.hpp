#ifndef EMPTY_RENDERABLE_HPP
#define EMPTY_RENDERABLE_HPP

#include "KeyframedHierarchicalRenderable.hpp"

class EmptyRenderable : public KeyframedHierarchicalRenderable
{
public:
    explicit EmptyRenderable(const ShaderProgramPtr& shader)
        : KeyframedHierarchicalRenderable(shader)
    {}

private:
    void do_draw() override {}
};

#endif
