#ifndef RAIN_RENDERABLE_HPP
#define RAIN_RENDERABLE_HPP

#include "HierarchicalRenderable.hpp"
#include "dynamics/Particle.hpp"

#include <glm/glm.hpp>

#include <random>
#include <vector>

class RainRenderable : public HierarchicalRenderable
{
public:
    RainRenderable(const std::vector<ParticlePtr>& particles,
                   const std::vector<glm::vec2>& drift,
                   const glm::vec3& center,
                   float horizontalRadius,
                   float bottom,
                   float top);

private:
    void do_draw() override;
    void do_animate(float time) override;

    std::vector<ParticlePtr> m_particles;
    std::vector<glm::vec2> m_drift;
    glm::vec3 m_center;
    float m_bottom;
    float m_top;
    float m_lastTime;
    std::mt19937 m_randomEngine;
    std::uniform_real_distribution<float> m_horizontalOffset;
};

#endif
