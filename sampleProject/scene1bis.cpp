#include <ShaderProgram.hpp>
#include <Viewer.hpp>

#include <CylinderMeshRenderable.hpp>
#include <FrameRenderable.hpp>
#include <GeometricTransformation.hpp>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <nlohmann/json.hpp>
#include <vector>
#include <map>
#include <texturing/CubeMapRenderable.hpp>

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

    // Add the shader program to the viewer
    viewer.addShaderProgram( flatShader );

    //Matrice de correction pour le passage Z-up -> Y-up entre blender et openGL
    const glm::quat axisCorrection = glm::angleAxis(glm::radians(-90.0f), glm::vec3(1, 0, 0));
    const glm::mat4 correctionMatrix = glm::mat4_cast(axisCorrection);

    std::map<std::string, MeshRenderablePtr> MeshMap;
    
    for (const MeshData& mesh : scene){
        if (mesh.type=="MESH"){
            // Create mesh
            MeshRenderablePtr cube = std::make_shared<MeshRenderable>(flatShader, mesh.path);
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

    viewer.startAnimation();


}

int main() 
{
    glm::vec4 background_color(0.7,0.7,0.7,1);
    Viewer viewer(1280,720, background_color);

    std::vector<MeshData> scene = open_Json("../../blender_files/scene1bis.json");
    viewer.getCamera().setViewMatrix( glm::lookAt( glm::vec3(1, 1, 1 ), glm::vec3(0, 0, 0), glm::vec3( 0, 1, 0 ) ) );
    ShaderProgramPtr cubeMapShader = std::make_shared<ShaderProgram>(  "../../sfmlGraphicsPipeline/shaders/cubeMapVertex.glsl",
                                                                "../../sfmlGraphicsPipeline/shaders/cubeMapFragment.glsl");
    viewer.addShaderProgram(cubeMapShader);
    
    std::string cubemap_dir = "../../sfmlGraphicsPipeline/textures/skybox";
    auto cubemap = std::make_shared<CubeMapRenderable>(cubeMapShader, cubemap_dir);
        viewer.addRenderable(cubemap);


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


