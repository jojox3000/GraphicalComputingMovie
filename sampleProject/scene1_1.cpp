#include <ShaderProgram.hpp>
#include <Viewer.hpp>
#include <Io.hpp>
#include <lighting/LightedMeshRenderable.hpp>
#include <lighting/Light.hpp>
#include <CylinderMeshRenderable.hpp>
#include <FrameRenderable.hpp>
#include <GeometricTransformation.hpp>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <nlohmann/json.hpp>
#include <vector>
#include <map>
#include <texturing/TexturedPlaneRenderable.hpp>
#include <dynamics/ParticleListRenderable.hpp>

#include <lighting/LightedMeshRenderable.hpp>
#include <lighting/LightedCubeRenderable.hpp>
#include <lighting/LightedCylinderRenderable.hpp>
#include <lighting/DirectionalLightRenderable.hpp>
#include <lighting/PointLightRenderable.hpp>
#include <lighting/SpotLightRenderable.hpp>
#include <FrameRenderable.hpp>
#include <dynamics/Particle.hpp>
#include <dynamics/ConstantForceField.hpp>
#include <dynamics/ParticleRenderable.hpp>
#include <dynamics/DynamicSystemRenderable.hpp>
#include <dynamics/EulerExplicitSolver.hpp>
#include <dynamics/MeshParticleRenderable.hpp>
#include <random>


// for convenience
using nlohmann::json;

struct KeyframeData {
    float time;
    glm::vec3 translation;
    glm::quat rotation;
    glm::vec3 scale;
};

struct MeshData{
    std::string name;
    std::string type;
    std::string path;
    glm::vec3 translation;
    glm::quat rotation;
    glm::vec3 scale;
    std::string parent_name;
    std::vector<KeyframeData> keyframes; 

    // Lumières
    std::string light_type;            // "SUN", "SPOT", "POINT"
    glm::vec3 color = glm::vec3(1.0f); // sRGB
    float energy = 0.0f;
    float exposure = 0.0f;
    float spot_size = 0.0f;            // radians, angle total
    float spot_blend = 0.0f;

    // Caméra
    float fov_y = 0.0f, clip_start = 0.1f, clip_end = 100.0f;
} ;

class EmptyRenderable : public KeyframedHierarchicalRenderable
{
public:
    explicit EmptyRenderable(const ShaderProgramPtr& shader)
        : KeyframedHierarchicalRenderable(shader)
    {}

private:
    void do_draw() override {}
};


class RainRenderable : public HierarchicalRenderable
{
public:
    RainRenderable(const std::vector<ParticlePtr>& particles,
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

private:
    void do_draw() override {}

    void do_animate(float time) override
    {
        const float dt = std::max(0.0f, std::min(time - m_lastTime, 0.1f));
        m_lastTime = time;

        for (std::size_t i = 0; i < m_particles.size(); ++i){
            ParticlePtr& particle = m_particles[i];
            glm::vec3 position = particle->getPosition();
            position.y -= 8.0f * dt;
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

    std::vector<ParticlePtr> m_particles;
    std::vector<glm::vec2> m_drift;
    glm::vec3 m_center;
    float m_bottom;
    float m_top;
    float m_lastTime;
    std::mt19937 m_randomEngine;
    std::uniform_real_distribution<float> m_horizontalOffset;
};

glm::vec3 readVec3(const json& j) {
    return {j.at(0).get<float>(),
            j.at(1).get<float>(),
            j.at(2).get<float>()};
}

glm::quat readQuat(const json& j) {
    // GLM's constructor takes (w, x, y, z).
    return {j.at(0).get<float>(),
            j.at(1).get<float>(),
            j.at(2).get<float>(),
            j.at(3).get<float>()};
}

//overloads from_json for the struct KeyframeData
void from_json(const json& j, KeyframeData& keyframe) {
    keyframe.time        = j.at("time").get<float>();
    keyframe.translation = readVec3(j.at("translation"));
    keyframe.rotation    = readQuat(j.at("rotation"));
    keyframe.scale       = readVec3(j.at("scale"));
}

std::vector<MeshData> open_Json(std::string filename){
    std::ifstream file(filename);
    json data = json::parse(file);

    std::vector<MeshData> meshes_data; 


    for (auto obj = data.begin(); obj != data.end(); ++obj){
        MeshData temp;
        temp.name = obj.key();
        temp.path = "../../sfmlGraphicsPipeline/meshes/"+obj.key()+".obj";
        temp.type = obj.value().at("type").get<std::string>();
        temp.parent_name = obj.value().at("parent")!= nullptr ? obj.value().at("parent") : "" ;

        temp.translation = readVec3(obj.value().at("translation"));
        temp.rotation = readQuat(obj.value().at("rotation"));
        temp.scale = readVec3(obj.value().at("scale"));

        //le get<KeyframeData> appelle from_json pour chaque KeyframeData
        temp.keyframes = obj.value().at("keyframes").get<std::vector<KeyframeData>>();
        
        const json& v = obj.value();

        if (temp.type == "LIGHT"){
            temp.light_type = v.at("light_type").get<std::string>();
            temp.color      = readVec3(v.at("color_srgb"));
            temp.energy     = v.value("energy", 0.0f);
            temp.exposure   = v.value("exposure", 0.0f);
            temp.spot_size  = v.value("spot_size", 0.0f);
            temp.spot_blend = v.value("spot_blend", 0.0f);
        }
        if (temp.type == "CAMERA"){
            temp.fov_y      = v.value("fov_y", 0.0f);
            temp.clip_start = v.value("clip_start", 0.1f);
            temp.clip_end   = v.value("clip_end", 100.0f);
        }

        meshes_data.push_back(temp);
    }

    return meshes_data;

}

void add_light_keyframes(const LightPtr& light, const MeshData& m, const glm::quat& axisCorrection)
{
    for (const KeyframeData& k : m.keyframes){
        // Repère monde Blender -> Y-up. Échelle forcée à 1 : une lumière n'a pas d'échelle utile,
        // et celle d'un parent déformerait la décomposition faite dans do_animate.
        light->addGlobalTransformKeyframe(
            GeometricTransformation(axisCorrection * k.translation,
                                    axisCorrection * k.rotation,
                                    glm::vec3(1.0f)),
            k.time);
    }
}

void create_lights(Viewer& viewer, const std::vector<MeshData>& scene,
                   const ShaderProgramPtr& flatShader, const glm::quat& axisCorrection)
{
    // Puissance des lumières
    const float kSun   = 0.8f;
    const float kSpot  = 1.7e-2f;  
    const float kPoint = 1.0e-1f;  

    for (const MeshData& m : scene){
        if (m.type != "LIGHT") continue;

        // Blender (Z-up) -> OpenGL (Y-up)
        glm::vec3 position  = axisCorrection * m.translation;
        glm::vec3 direction = glm::normalize(axisCorrection * (m.rotation * glm::vec3(0, 0, -1)));

        // Blender : puissance effective = energy * 2^exposure
        float intensity = m.energy * std::pow(2.0f, m.exposure);
        glm::vec3 ambient(0.0f);

        if (m.light_type == "SUN"){
            glm::vec3 diffuse = m.color * intensity * kSun;
            auto light = std::make_shared<DirectionalLight>(direction, ambient, diffuse, diffuse);
            light->setGlobalTransform(getTranslationMatrix(position) * light->getGlobalTransform());
            auto renderable = std::make_shared<DirectionalLightRenderable>(flatShader, light);
            renderable->setLocalTransform(getScaleMatrix(0.5));
            viewer.addDirectionalLight(light);
            add_light_keyframes(light, m, axisCorrection);
        }
        else if (m.light_type == "SPOT"){
            glm::vec3 diffuse = m.color * intensity * kSpot;
            float half  = m.spot_size * 0.5f;
            float outer = std::cos(half);
            float inner = std::cos(half * (1.0f - m.spot_blend));
            auto light = std::make_shared<SpotLight>(position, direction, ambient, diffuse, diffuse,
                                                     1.0f, 0.0f, 0.0f, inner, outer);
            auto renderable = std::make_shared<SpotLightRenderable>(flatShader, light);
            renderable->setLocalTransform(glm::scale(glm::mat4(1.0), glm::vec3(0.5f)));
            viewer.addSpotLight(light);
            add_light_keyframes(light, m, axisCorrection);
        }
        else if (m.light_type == "POINT"){
            glm::vec3 diffuse = m.color * intensity * kPoint;
            auto light = std::make_shared<PointLight>(position, ambient, diffuse, diffuse,
                                                      1.0f, 0.5f, 0.0f);
            viewer.addPointLight(light);
            add_light_keyframes(light, m, axisCorrection);
        }
        
    }
    
}

void add_rainfall(Viewer& viewer)
{
    const glm::vec3 center = viewer.getCamera().getPosition();
    const float horizontalRadius = 30.0f;
    const float bottom = center.y - 5.0f;
    const float top = center.y + 25.0f;
    const std::size_t particleCount = 10000;

    std::mt19937 randomEngine(std::random_device{}());
    std::uniform_real_distribution<float> xzOffset(-horizontalRadius, horizontalRadius);
    std::uniform_real_distribution<float> yOffset(bottom, top);
    std::uniform_real_distribution<float> radius(0.005f, 0.03f);
    std::uniform_real_distribution<float> drift(-0.2f, 0.2f);

    std::vector<ParticlePtr> particles;
    std::vector<glm::vec2> driftSpeeds;
    particles.reserve(particleCount);
    driftSpeeds.reserve(particleCount);
    for (std::size_t i = 0; i < particleCount; ++i){
        const glm::vec3 position(
            center.x + xzOffset(randomEngine),
            yOffset(randomEngine),
            center.z + xzOffset(randomEngine));
        particles.push_back(std::make_shared<Particle>(
            position, glm::vec3(0.0f), 1.0f, radius(randomEngine)));
        driftSpeeds.emplace_back(drift(randomEngine), drift(randomEngine));
    }

    ShaderProgramPtr rainShader = std::make_shared<ShaderProgram>(
        "../../sfmlGraphicsPipeline/shaders/rainVertex.glsl",
        "../../sfmlGraphicsPipeline/shaders/rainFragment.glsl");
    viewer.addShaderProgram(rainShader);

    auto rainfall = std::make_shared<RainRenderable>(
        particles, driftSpeeds, center, horizontalRadius, bottom, top);
    auto particleRenderer = std::make_shared<ParticleListRenderable>(
        rainShader, particles, 6u, 8u);
    HierarchicalRenderable::addChild(rainfall, particleRenderer);
    viewer.addRenderable(rainfall);
}

void initialize_scene( Viewer& viewer, std::vector<MeshData>& scene )
{
    // Create a shader program
    ShaderProgramPtr flatShader = std::make_shared<ShaderProgram>(
        "../../sfmlGraphicsPipeline/shaders/flatVertex.glsl",
        "../../sfmlGraphicsPipeline/shaders/flatFragment.glsl");
    ShaderProgramPtr phong_shader = std::make_shared<ShaderProgram>(
        "../../sfmlGraphicsPipeline/shaders/phongVertex.glsl",
        "../../sfmlGraphicsPipeline/shaders/phongFragment.glsl");
    ShaderProgramPtr texture_shader = std::make_shared<ShaderProgram>(
        "../../sfmlGraphicsPipeline/shaders/simpleTextureVertex.glsl",
        "../../sfmlGraphicsPipeline/shaders/simpleTextureFragment.glsl");

    // Add the shader program to the viewer
    viewer.addShaderProgram( phong_shader );
    viewer.addShaderProgram( texture_shader );


    //Matrice de correction pour le passage Z-up -> Y-up entre blender et openGL
    const glm::quat axisCorrection = glm::angleAxis(glm::radians(-90.0f), glm::vec3(1, 0, 0));
    const glm::mat4 correctionMatrix = glm::mat4_cast(axisCorrection);

    std::map<std::string, KeyframedHierarchicalRenderablePtr> MeshMap;
    

    const std::string mtl_basepath = "../../sfmlGraphicsPipeline/meshes/";

    std::vector<std::vector<glm::vec3>> all_positions;
    std::vector<std::vector<glm::vec3>> all_normals;
    std::vector<std::vector<glm::vec2>> all_texcoords;
    std::vector<std::vector<unsigned int>> all_indices;
    std::vector<MaterialPtr> materials;
    std::vector<glm::vec4> colors;

    //pour le physics based
    DynamicSystemPtr system = std::make_shared<DynamicSystem>();
    system->setSolver(std::make_shared<EulerExplicitSolver>());
    system->setDt(0.01);
    DynamicSystemRenderablePtr systemRenderable = std::make_shared<DynamicSystemRenderable>(system);
    viewer.addRenderable(systemRenderable);

    for (const MeshData& mesh : scene){
        if (mesh.type=="MESH"){
            if (mesh.name == "background") continue;

            if (mesh.name == "clope") {
                read_obj_with_materials(mesh.path, mtl_basepath, all_positions, all_normals, all_texcoords, materials);

                // Conversion Blender (Z-up) -> OpenGL (Y-up), comme pour le reste
                glm::vec3 startPos = axisCorrection * mesh.translation;
                glm::quat startRot = axisCorrection * mesh.rotation;

                ParticlePtr clopePart = std::make_shared<Particle>(
                    startPos, glm::vec3(0.0f, 5.0f, 3.0f), /*masse*/ 1.5f, /*rayon*/ 0.05f);
                system->addParticle(clopePart);

                auto clope = std::make_shared<MeshParticleRenderable>(
                    phong_shader, all_positions[0], all_normals[0], colors, materials[0],
                    clopePart, startRot, /*omega*/ glm::vec3(3.0f, 5.0f, 1.0f), /*damping*/ 1.0f,
                    mesh.scale);
                for (int i = 1; i < (int)materials.size(); ++i) {
                    auto part = std::make_shared<LightedMeshRenderable>(
                        phong_shader, all_positions[i], all_normals[i], colors, materials[i]);
                    HierarchicalRenderable::addChild(clope, part);
                }
                HierarchicalRenderable::addChild(systemRenderable, clope);
                MeshMap[mesh.name] = clope;
                continue;   // pas de MeshMap, pas de keyframes pour la clope
            }

            // Create mesh
            read_obj_with_materials(mesh.path, mtl_basepath, all_positions, all_normals, all_texcoords, materials);
            int n_object = materials.size();
            std::vector<glm::vec4> colors;
            KeyframedHierarchicalRenderablePtr cube;

            cube = std::make_shared<LightedMeshRenderable>(
                phong_shader, all_positions[0], all_normals[0], colors, materials[0]);
            for (int i = 1 ; i < n_object ; ++i){
                LightedMeshRenderablePtr part = std::make_shared<LightedMeshRenderable>(
                    phong_shader, all_positions[i], all_normals[i], colors, materials[i]);
                HierarchicalRenderable::addChild(cube, part);
            }

            const glm::mat4 importedTransform = GeometricTransformation(mesh.translation, mesh.rotation, mesh.scale).toMatrix();

            if(mesh.parent_name == ""){
                cube->setGlobalTransform(correctionMatrix * importedTransform);
            }
            else{
                cube->setGlobalTransform(importedTransform);

            }
            // Add mesh to the viewer
            MeshMap[mesh.name] = cube;
        
        }

        if (mesh.type == "EMPTY"){
            auto empty = std::make_shared<EmptyRenderable>(phong_shader);
            const glm::mat4 importedTransform =
                GeometricTransformation(mesh.translation, mesh.rotation, mesh.scale).toMatrix();

            if (mesh.parent_name == ""){
                empty->setGlobalTransform(correctionMatrix * importedTransform);
            }
            else{
                empty->setGlobalTransform(importedTransform);
            }
            MeshMap[mesh.name] = empty;
        }

        if (mesh.type == "CAMERA")
        {
            const glm::mat4 cameraWorldTransform =
                correctionMatrix * GeometricTransformation(
                    mesh.translation, mesh.rotation, glm::vec3(1.0f)).toMatrix();
            viewer.getCamera().setViewMatrix(glm::inverse(cameraWorldTransform));
            viewer.getCamera().setFov(mesh.fov_y);
            viewer.getCamera().setZnear(mesh.clip_start);
            viewer.getCamera().setZfar(mesh.clip_end);
        }
        if ((mesh.type=="MESH"|| mesh.type=="EMPTY") && !mesh.keyframes.empty()){
            for (const KeyframeData& keyframe : mesh.keyframes){
                if (mesh.parent_name == ""){
                    MeshMap.at(mesh.name)->addGlobalTransformKeyframe(
                        GeometricTransformation(axisCorrection*keyframe.translation,axisCorrection*keyframe.rotation,keyframe.scale),keyframe.time);
                }else{
                    MeshMap.at(mesh.name)->addGlobalTransformKeyframe(
                        GeometricTransformation(keyframe.translation,keyframe.rotation,keyframe.scale),keyframe.time);
                }
               
            }
        }
        

    }
    for (const MeshData& mesh : scene){
        if ((mesh.type != "MESH" && mesh.type != "EMPTY") || mesh.name == "background" || mesh.name == "clope") continue;
        if (mesh.parent_name != ""){
            HierarchicalRenderable::addChild( MeshMap.at(mesh.parent_name), MeshMap.at(mesh.name));
        }
        else{
            viewer.addRenderable(MeshMap.at(mesh.name));
        }
    }


    ConstantForceFieldPtr gravity = std::make_shared<ConstantForceField>(system->getParticles(), DynamicSystem::gravity);
    system->addForceField(gravity);

    // Sol : remplace floorY par la hauteur du sol de ta scène, en Y-up
    float floorY = 0.0f;
    system->addPlaneObstacle(std::make_shared<Plane>(glm::vec3(0,1,0), glm::vec3(0,floorY,0)));
    system->setCollisionsDetection(false);
    system->setRestitution(0.2f);

    const std::string backgroundImagePath = "../../background_images/image(7).png";
    sf::Image backgroundImage;
    if (!backgroundImage.loadFromFile(backgroundImagePath))
    {
        throw std::runtime_error("Failed to load background image: " + backgroundImagePath);
    }

    auto background = std::make_shared<TexturedPlaneRenderable>(
        texture_shader, backgroundImagePath);
    const float backgroundDistance = viewer.getCamera().zfar() * 0.9f;
    const float halfHeight = backgroundDistance * std::tan(viewer.getCamera().fov() * 0.5f);
    const float halfWidth = halfHeight * viewer.getCamera().ratio();
    const glm::mat4 cameraWorldTransform = glm::inverse(viewer.getCamera().viewMatrix());
    background->setGlobalTransform(
        cameraWorldTransform *
        glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -backgroundDistance)) *
        glm::scale(glm::mat4(1.0f), glm::vec3(4.0f * halfWidth, 4.0f * halfHeight, 1.0f)));
    background->priority() = 100;
    viewer.addRenderable(background);

    add_rainfall(viewer);
    create_lights(viewer, scene, flatShader, axisCorrection);
    viewer.startAnimation();


}

int main() 
{
    glm::vec4 background_color(0.7,0.7,0.7,1);
    Viewer viewer(1280,720, background_color);

    std::vector<MeshData> scene = open_Json("../../blender_files/scene1_1.json");
    initialize_scene(viewer,scene);

    while( viewer.isRunning() )
    {
        viewer.handleEvent();
        viewer.animate();
        viewer.draw();
        viewer.display();
    }	

    return EXIT_SUCCESS;

}


