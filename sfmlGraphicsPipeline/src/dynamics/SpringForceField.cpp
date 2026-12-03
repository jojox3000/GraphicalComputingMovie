#include "./../../include/dynamics/SpringForceField.hpp"

SpringForceField::SpringForceField(const ParticlePtr p1, const ParticlePtr p2, float stiffness, float equilibriumLength, float damping) :
    m_p1(p1),
    m_p2(p2),
    m_stiffness(stiffness),
    m_equilibriumLength(equilibriumLength),
    m_damping(damping)
{}

void SpringForceField::do_addForce()
{
    //TODO: Implement a damped spring
    //Functions to use:
    //glm::length( vec3 ): Return the length of a vector
    //glm::normalize( vec3 ): Return the normalization of a vector
    //Particle::getVelocity(), Particle::getForce(), Particle::setForce()
    //Nb:   Compute force ONLY IF the displacement length is above std::numeric_limits<float>::epsilon()
    //      Otherwise the computation is useless

    //Compute displacement vector
    glm::vec3 d_v = m_p1->getPosition() - m_p2->getPosition();

    //Compute displacement length
    float d_l =  glm::length(d_v);

    //Compute spring force corresponding to the displacement 
    //If the displacement is measurable by the computer (otherwise no force)
    if (d_l > std::numeric_limits<float>::epsilon()){
        glm::vec3 fk = -m_stiffness*(d_l - m_equilibriumLength) * glm::normalize(d_v);
        glm::vec3 fkc = -m_damping*((m_p1->getVelocity()-m_p2->getVelocity())*glm::normalize(d_v))*glm::normalize(d_v);
        glm::vec3 f = fk + fkc;
        m_p1->setForce(m_p1->getForce() + f);
        m_p2->setForce(m_p2->getForce() - f);

    }
}

ParticlePtr SpringForceField::getParticle1() const
{
    return m_p1;
}

ParticlePtr SpringForceField::getParticle2() const
{
    return m_p2;
}
