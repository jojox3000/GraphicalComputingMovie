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
#include <nlohmann/json.hpp>
#include <vector>
#include <map>

#include <lighting/LightedMeshRenderable.hpp>
#include <lighting/LightedCubeRenderable.hpp>
#include <lighting/LightedCylinderRenderable.hpp>
#include <lighting/DirectionalLightRenderable.hpp>
#include <lighting/PointLightRenderable.hpp>
#include <lighting/SpotLightRenderable.hpp>
#include <FrameRenderable.hpp>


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
} ;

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
        
        meshes_data.push_back(temp);
    }

    return meshes_data;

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

    // Add the shader program to the viewer
    viewer.addShaderProgram( phong_shader );


    //Matrice de correction pour le passage Z-up -> Y-up entre blender et openGL
    const glm::quat axisCorrection = glm::angleAxis(glm::radians(-90.0f), glm::vec3(1, 0, 0));
    const glm::mat4 correctionMatrix = glm::mat4_cast(axisCorrection);

    std::map<std::string, LightedMeshRenderablePtr> MeshMap;
    

    const std::string mtl_basepath = "../../sfmlGraphicsPipeline/meshes/";

    std::vector<std::vector<glm::vec3>> all_positions;
    std::vector<std::vector<glm::vec3>> all_normals;
    std::vector<std::vector<glm::vec2>> all_texcoords;
    std::vector<std::vector<unsigned int>> all_indices;
    std::vector<MaterialPtr> materials;

    for (const MeshData& mesh : scene){
        if (mesh.type=="MESH"){
            // Create mesh
            read_obj_with_materials(mesh.path, mtl_basepath, all_positions, all_normals, all_texcoords, materials);
            int n_object = materials.size();
            std::vector<glm::vec4> colors;
            LightedMeshRenderablePtr cube;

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
//        if (mesh.type=="CAMERA"){
//            viewer.getCamera().setViewMatrix(glm::inverse(GeometricTransformation(mesh.translation,mesh.rotation,mesh.scale).toMatrix()));
//        }
        if (!mesh.keyframes.empty()){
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
        if (mesh.type != "MESH") continue;
        if (mesh.parent_name != ""){
            HierarchicalRenderable::addChild( MeshMap.at(mesh.parent_name), MeshMap.at(mesh.name));
        }
        else{
            viewer.addRenderable(MeshMap.at(mesh.name));
        }
    }

    glm::mat4 globalTransformation, localTransformation;

        //Define a directional light for the whole scene
    glm::vec3 d_direction = glm::normalize(glm::vec3(0.0,-1.0,-1.0));
    glm::vec3 d_ambient(0.0,0.0,0.0), d_diffuse(0.3,0.3,0.1), d_specular(0.3,0.3,0.1);
    //glm::vec3 d_ambient(0.0,0.0,0.0), d_diffuse(0.0,0.0,0.0), d_specular(0.0,0.0,0.0);
    glm::vec3 lightPosition(0.0,5.0,8.0);
    DirectionalLightPtr directionalLight = std::make_shared<DirectionalLight>(d_direction, d_ambient, d_diffuse, d_specular);
    directionalLight->setGlobalTransform(getTranslationMatrix(lightPosition) * directionalLight->getGlobalTransform());
    //Add a renderable to display the light and control it via mouse/key event
    DirectionalLightRenderablePtr directionalLightRenderable = std::make_shared<DirectionalLightRenderable>(flatShader, directionalLight);
    localTransformation = getScaleMatrix(0.5);
    directionalLightRenderable->setLocalTransform(localTransformation);
    viewer.addDirectionalLight(directionalLight);
    viewer.addRenderable(directionalLightRenderable);

        //Define a spot light
    glm::vec3 s_position(0.0,5.0,-8.0), s_spotDirection = glm::normalize(glm::vec3(0.0,-1.0,1.0));
    //glm::vec3 s_ambient(0.0,0.0,0.0), s_diffuse(0.0,0.0,0.0), s_specular(0.0,0.0,0.0);
    glm::vec3 s_ambient(0.0,0.0,0.0), s_diffuse(0.5,0.5,0.5), s_specular(0.5,0.5,0.5);
    float s_constant=1.0, s_linear=0.0, s_quadratic=0.0;
    float s_innerCutOff=std::cos(glm::radians(15.0f)), s_outerCutOff=std::cos(glm::radians(20.0f));
    SpotLightPtr spotLight = std::make_shared<SpotLight>(s_position, s_spotDirection,
                                                         s_ambient, s_diffuse, s_specular,
                                                         s_constant, s_linear, s_quadratic,
                                                         s_innerCutOff, s_outerCutOff);
    SpotLightRenderablePtr spotLightRenderable = std::make_shared<SpotLightRenderable>(flatShader, spotLight);
    localTransformation = glm::scale(glm::mat4(1.0), glm::vec3(0.5,0.5,0.5));
    spotLightRenderable->setLocalTransform(localTransformation);
    viewer.addSpotLight(spotLight);
    viewer.addRenderable(spotLightRenderable);

    viewer.startAnimation();


}

int main() 
{
    glm::vec4 background_color(0.7,0.7,0.7,1);
    Viewer viewer(1280,720, background_color);

    std::vector<MeshData> scene = open_Json("../../blender_files/scene1.json");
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


