#ifndef MESH_PARTICLE_RENDERABLE_HPP
#define MESH_PARTICLE_RENDERABLE_HPP

#include <vector>
#include <memory>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "../lighting/LightedMeshRenderable.hpp"
#include "Particle.hpp"

/**@brief Mesh qui suit une particule.
 *
 * La particule porte la physique (position, vitesse). Ce renderable ne fait
 * que recopier sa position à chaque frame, et applique en plus une rotation
 * décorative à vitesse angulaire (quasi) constante.
 */
class MeshParticleRenderable : public LightedMeshRenderable
{
public:
    /**
     * @param program          Shader (Phong).
     * @param positions        Positions des sommets du mesh (origine au centre de l'objet).
     * @param normals          Normales.
     * @param colors           Couleurs (peut être vide, comme dans ta scène).
     * @param material         Matériau issu du .mtl.
     * @param particle         Particule physique suivie par le mesh.
     * @param initialRotation  Orientation du mesh au moment du lâcher.
     * @param angularVelocity  Vitesse angulaire décorative (rad/s, repère monde).
     * @param angularDamping   Amortissement de la rotation (1/s), 0 = constante.
     */
    MeshParticleRenderable(const ShaderProgramPtr& program,
                           const std::vector<glm::vec3>& positions,
                           const std::vector<glm::vec3>& normals,
                           const std::vector<glm::vec4>& colors,
                           const MaterialPtr& material,
                           const ParticlePtr& particle,
                           const glm::quat& initialRotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f),
                           const glm::vec3& angularVelocity = glm::vec3(0.0f),
                           float angularDamping = 0.0f,
                           const glm::vec3& scale = glm::vec3(1.0f));

    ~MeshParticleRenderable();

    void setAngularVelocity(const glm::vec3& omega);
    void setAngularDamping(float damping);
    void setOrientation(const glm::quat& q);

    const ParticlePtr& getParticle() const;

protected:
    /** Met à jour la transformation globale depuis la particule. */
    void do_animate(float time) override;

private:
    ParticlePtr m_particle;
    glm::quat   m_orientation;
    glm::vec3   m_angularVelocity;
    float       m_angularDamping;
    glm::vec3   m_scale;

    float m_lastTime;
    bool  m_firstFrame;
};

typedef std::shared_ptr<MeshParticleRenderable> MeshParticleRenderablePtr;

#endif // MESH_PARTICLE_RENDERABLE_HPP