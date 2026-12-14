#include <dynamics/MeshParticleRenderable.hpp>

MeshParticleRenderable::MeshParticleRenderable(const ShaderProgramPtr& program,
                    const std::vector<glm::vec3>& positions,
                    const std::vector<glm::vec3>& normals,
                    const std::vector<glm::vec4>& colors,
                    const MaterialPtr& material,
                    const ParticlePtr& particle,
                    const glm::quat& initialRotation,
                    const glm::vec3& angularVelocity,
                    float angularDamping,
                    const glm::vec3& scale)
    : LightedMeshRenderable(program, positions, normals, colors, material),
      m_particle(particle),
      m_orientation(initialRotation),
      m_angularVelocity(angularVelocity),
      m_angularDamping(angularDamping),
      m_scale(scale),
      m_lastTime(0.0f),
      m_firstFrame(true)
{}

MeshParticleRenderable::~MeshParticleRenderable(){}

void MeshParticleRenderable::setAngularVelocity(const glm::vec3& omega){
    m_angularVelocity = omega;
}
void MeshParticleRenderable::setAngularDamping(float damping){
    m_angularDamping = damping;
}
void MeshParticleRenderable::setOrientation(const glm::quat& q){
    m_orientation = q;
}

const ParticlePtr& MeshParticleRenderable::getParticle() const{
    return m_particle;
}

void MeshParticleRenderable::do_animate(float time){
    float dt = 0.0f;
    if (!m_firstFrame) dt = time - m_lastTime;
    m_lastTime = time;
    m_firstFrame = false;

    // Intégration de l'orientation (rotation décorative)
    float speed = glm::length(m_angularVelocity);
    if (dt > 0.0f && speed > 1e-6f) {
        glm::quat dq = glm::angleAxis(speed * dt, m_angularVelocity / speed);
        m_orientation = glm::normalize(dq * m_orientation);
        m_angularVelocity *= std::exp(-m_angularDamping * dt);
    }

    // Position physique + orientation décorative
    glm::mat4 T = glm::translate(glm::mat4(1.0f), m_particle->getPosition());
    glm::mat4 R = glm::mat4_cast(m_orientation);
    glm::mat4 S = glm::scale(glm::mat4(1.0f), m_scale);
    setGlobalTransform(T * R * S);
}

