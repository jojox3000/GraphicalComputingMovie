#include "./../../include/dynamics/EulerExplicitSolver.hpp"
#include "./../../include/dynamics/Particle.hpp"

EulerExplicitSolver::EulerExplicitSolver()
{

}

EulerExplicitSolver::~EulerExplicitSolver()
{

}

void EulerExplicitSolver::do_solve(const float& dt, std::vector<ParticlePtr>& particles)
{
    for(ParticlePtr p : particles)
    {
        if(!p->isFixed())
        {
            //TODO: Implement explicit euler solver
            //Functions to use:
            //Particle::getPosition(), Particle::getVelocity(), Particle::getMass(), Particle::getForce()
            //Particle::setPosition(), Particle::setVelocity()

            glm::vec3 v_dt = p->getVelocity()+(1/p->getMass())*dt*p->getForce();
            p->setVelocity(v_dt);
            p->setPosition(p->getPosition()+dt*v_dt);
        }
    }
}
