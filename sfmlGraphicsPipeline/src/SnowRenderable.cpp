#include "SnowRenderable.hpp"

#include <algorithm>

SnowRenderable::SnowRenderable(const std::vector<ParticlePtr>& particles,
                               const std::vector<glm::vec2>& drift,
                               const glm::vec3& center,
                               float horizontalRadius,
                               float bottom,
                               float top)
    : HierarchicalRenderable(nullptr),
      m_particles(particles),
      m_drift(drift),
      m_center(center),
      m_bottom(bottom),
      m_top(top),
      m_lastTime(0.0f),
      m_randomEngine(std::random_device{}()),
      m_horizontalOffset(-horizontalRadius, horizontalRadius)
{}

void SnowRenderable::do_draw()
{}

void SnowRenderable::do_animate(float time)
{
    const float dt = std::max(0.0f, std::min(time - m_lastTime, 0.1f));
    m_lastTime = time;

    for (std::size_t i = 0; i < m_particles.size(); ++i){
        const ParticlePtr& particle = m_particles[i];
        glm::vec3 position = particle->getPosition();
        position.y -= 2.0f * dt;
        position.x += m_drift[i].x * dt;
        position.z += m_drift[i].y * dt;

        if (position.y < m_bottom){
            position.x = m_center.x + m_horizontalOffset(m_randomEngine);
            position.y = m_top;
            position.z = m_center.z + m_horizontalOffset(m_randomEngine);
        }

        particle->setPosition(position);
    }
}
