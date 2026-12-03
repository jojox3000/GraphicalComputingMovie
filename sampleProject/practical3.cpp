#include <Viewer.hpp>
#include <ShaderProgram.hpp>
#include <FrameRenderable.hpp>
#include <HierarchicalRenderable.hpp>
#include <CylinderMeshRenderable.hpp>
#include <MeshRenderable.hpp>
#include <SphereMeshRenderable.hpp>

void initialize_scene( Viewer& viewer )
{
	ShaderProgramPtr flatShader = std::make_shared<ShaderProgram>(
        "../../sfmlGraphicsPipeline/shaders/flatVertex.glsl",
        "../../sfmlGraphicsPipeline/shaders/flatFragment.glsl");

	viewer.addShaderProgram( flatShader );
	
	//Frame
	FrameRenderablePtr frame = std::make_shared<FrameRenderable>(flatShader);
	viewer.addRenderable(frame);

	// TODO: Add an hierarchical structure of 3D objects.
	// create programs ( you can use the same program for both the child and parent )
	//ShaderProgramPtr parentProg = std :: make_shared < ShaderProgram >(	flatShader ) ;
	//ShaderProgramPtr childProg = std :: make_shared < ShaderProgram >( flatShader	) ;

	//viewer . addShaderProgram ( parentProg ) ;
	//viewer . addShaderProgram ( childProg ) ;

	// Create renderables
		// Create a cylinder
    bool indexed = false; // indexed version already implemented
    unsigned int slices = 20u; // number of slices
    bool vertex_normals = false; // use vertex normals ? else triangle normals
		

	CylinderMeshRenderablePtr cylinder0 = std::make_shared<CylinderMeshRenderable>(flatShader, indexed, slices, vertex_normals);

	CylinderMeshRenderablePtr cylinder1 = std::make_shared<CylinderMeshRenderable>(flatShader, indexed, slices, vertex_normals);
	CylinderMeshRenderablePtr cylinder2 = std::make_shared<CylinderMeshRenderable>(flatShader, indexed, slices, vertex_normals);

	CylinderMeshRenderablePtr cylinder1_1 = std::make_shared<CylinderMeshRenderable>(flatShader, indexed, slices, vertex_normals);
	CylinderMeshRenderablePtr cylinder1_2 = std::make_shared<CylinderMeshRenderable>(flatShader, indexed, slices, vertex_normals);
	CylinderMeshRenderablePtr cylinder2_1 = std::make_shared<CylinderMeshRenderable>(flatShader, indexed, slices, vertex_normals);
	CylinderMeshRenderablePtr cylinder2_2 = std::make_shared<CylinderMeshRenderable>(flatShader, indexed, slices, vertex_normals);

	// For each element of the hierarchy ,
	// Set local transform and global transform
	cylinder0->setLocalTransform(getScaleMatrix(0.5,0.5,4));
	cylinder1->setLocalTransform(getScaleMatrix(0.5,0.5,4));
	cylinder2->setLocalTransform(getScaleMatrix(0.5,0.5,4));



	cylinder1_1->setLocalTransform(getTranslationMatrix(0,0,4)*getRotationMatrix(0.5, glm::vec3(0,1,0))*getScaleMatrix(0.5,0.5,4));
	cylinder1_2->setLocalTransform(getTranslationMatrix(0,0,4)*getRotationMatrix(-0.5, glm::vec3(0,1,0))*getScaleMatrix(0.5,0.5,4));
	cylinder2_1->setLocalTransform(getTranslationMatrix(0,0,4)*getRotationMatrix(0.5, glm::vec3(0,1,0))*getScaleMatrix(0.5,0.5,4));
	cylinder2_2->setLocalTransform(getTranslationMatrix(0,0,4)*getRotationMatrix(-0.5, glm::vec3(0,1,0))*getScaleMatrix(0.5,0.5,4));
	cylinder1->setGlobalTransform(getTranslationMatrix(0,0,4)*getRotationMatrix(0.5, glm::vec3(0,1,0)));
	cylinder2->setGlobalTransform(getTranslationMatrix(0,0,4)*getRotationMatrix(-0.5, glm::vec3(0,1,0)));

	// Define parent / children relationships
	HierarchicalRenderable :: addChild ( cylinder0 , cylinder1 ) ;
	HierarchicalRenderable :: addChild ( cylinder0 , cylinder2 ) ;
	HierarchicalRenderable :: addChild ( cylinder1 , cylinder1_1 ) ;
	HierarchicalRenderable :: addChild ( cylinder1 , cylinder1_2 ) ;
	HierarchicalRenderable :: addChild ( cylinder2 , cylinder2_1 ) ;
	HierarchicalRenderable :: addChild ( cylinder2 , cylinder2_2 ) ;


	// Add the root of the hierarchy to the viewer
	viewer . addRenderable ( cylinder0 ) ;
}

int main() 
{
	Viewer viewer(1280,720);
	initialize_scene(viewer);

	while( viewer.isRunning() )
	{
		viewer.handleEvent();
		viewer.animate();
		viewer.draw();
		viewer.display();
	}	

	return EXIT_SUCCESS;
}
