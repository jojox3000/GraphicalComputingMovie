#include "./../include/CubeRenderable.hpp"
#include "./../include/gl_helper.hpp"
#include "./../include/log.hpp"
#include "./../include/Utils.hpp"

#include <glm/gtc/type_ptr.hpp>
#include <GL/glew.h>


CubeRenderable::CubeRenderable(ShaderProgramPtr shaderProgram)
  : Renderable(shaderProgram), m_vBuffer(0)
{

	// List of colors
	m_colors.push_back(glm::vec4 (1,0,0,1));
	m_colors.push_back(glm::vec4 (0,1,0,1));
	m_colors.push_back(glm::vec4 (0,0,1,1));



	//Face 1
    m_positions.push_back(glm::vec3(-0.5, -0.5, -0.5));
    m_positions.push_back(glm::vec3(0.5, 0.5, -0.5));
    m_positions.push_back(glm::vec3(0.5, -0.5, -0.5));

    //Face 2
    m_positions.push_back(glm::vec3(-0.5, -0.5, -0.5));
    m_positions.push_back(glm::vec3(-0.5, 0.5, -0.5));
    m_positions.push_back(glm::vec3(0.5, 0.5, -0.5));

    //Face 3
    m_positions.push_back(glm::vec3(0.5, -0.5, -0.5));
    m_positions.push_back(glm::vec3(0.5, 0.5, 0.5));
    m_positions.push_back(glm::vec3(0.5, -0.5, 0.5));

    //Face 4
    m_positions.push_back(glm::vec3(0.5, -0.5, -0.5));
    m_positions.push_back(glm::vec3(0.5, 0.5, -0.5));
    m_positions.push_back(glm::vec3(0.5, 0.5, 0.5));

    //Face 5
    m_positions.push_back(glm::vec3(-0.5, 0.5, 0.5));
    m_positions.push_back(glm::vec3(-0.5, -0.5, 0.5));
    m_positions.push_back(glm::vec3(0.5, -0.5, 0.5));

    //Face 6
    m_positions.push_back(glm::vec3(-0.5, 0.5, 0.5));
    m_positions.push_back(glm::vec3(0.5, -0.5, 0.5));
    m_positions.push_back(glm::vec3(0.5, 0.5, 0.5));

    //Face 7
    m_positions.push_back(glm::vec3(-0.5, -0.5, 0.5));
    m_positions.push_back(glm::vec3(-0.5, 0.5, -0.5));
    m_positions.push_back(glm::vec3(-0.5, -0.5, -0.5));

    //Face 8
    m_positions.push_back(glm::vec3(-0.5, -0.5, 0.5));
    m_positions.push_back(glm::vec3(-0.5, 0.5, 0.5));
    m_positions.push_back(glm::vec3(-0.5, 0.5, -0.5));

    //Face 9
    m_positions.push_back(glm::vec3(-0.5, 0.5, -0.5));
    m_positions.push_back(glm::vec3(0.5, 0.5, 0.5));
    m_positions.push_back(glm::vec3(0.5, 0.5, -0.5));

    //Face 10
    m_positions.push_back(glm::vec3(-0.5, 0.5, -0.5));
    m_positions.push_back(glm::vec3(-0.5, 0.5, 0.5));
    m_positions.push_back(glm::vec3(0.5, 0.5, 0.5));

    //Face 11
    m_positions.push_back(glm::vec3(-0.5, -0.5, 0.5));
    m_positions.push_back(glm::vec3(-0.5, -0.5, -0.5));
    m_positions.push_back(glm::vec3(0.5, -0.5, -0.5));

    //Face 12
    m_positions.push_back(glm::vec3(-0.5, -0.5, 0.5));
    m_positions.push_back(glm::vec3(0.5, -0.5, -0.5));
    m_positions.push_back(glm::vec3(0.5, -0.5, 0.5));


	// Set the model matrix to identity
	m_model = glm::mat4(1.0);

	//Create buffers
	glGenBuffers(1, &m_vBuffer); //vertices
	glGenBuffers(1, &m_cBuffer);

	//Activate buffer and send data to the graphics card
	glBindBuffer(GL_ARRAY_BUFFER, m_vBuffer);
	glBufferData(GL_ARRAY_BUFFER, m_positions.size()*sizeof(glm::vec3), m_positions.data(), GL_STATIC_DRAW);

	glBindBuffer(GL_ARRAY_BUFFER, m_cBuffer);
	glBufferData(GL_ARRAY_BUFFER, m_colors.size()*sizeof(glm::vec4), m_colors.data(), GL_STATIC_DRAW);

}	

void CubeRenderable::do_draw()
{
	// Get the identifier ( location ) of the uniform modelMat in the shader program
	int modelLocation = m_shaderProgram->getUniformLocation("modelMat");
	// Send the data corresponding to this identifier on the GPU
	glUniformMatrix4fv( modelLocation , 1, GL_FALSE , glm::value_ptr( m_model ));

	// Get the identifier of the attribute vPosition in the shader program
	int positionLocation = m_shaderProgram->getAttributeLocation("vPosition");
	// Activate the attribute array at this location
	glEnableVertexAttribArray( positionLocation );
	// Bind the position buffer on the GL_ARRAY_BUFFER target
	glBindBuffer( GL_ARRAY_BUFFER , m_vBuffer );
	// Specify the location and the format of the vertex position attribute
	glVertexAttribPointer( positionLocation, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

	// Get the identifier of the attribute vPosition in the shader program
	int colorLocation = m_shaderProgram->getAttributeLocation("vColor");
	// Activate the attribute array at this location
	glEnableVertexAttribArray( colorLocation );
	// Bind the position buffer on the GL_ARRAY_BUFFER target
	glBindBuffer( GL_ARRAY_BUFFER , m_cBuffer );
	// Specify the location and the format of the vertex position attribute
	glVertexAttribPointer( colorLocation, 4, GL_FLOAT, GL_FALSE, 0, (void*)0);


	// Draw the triangles
	glDrawArrays( GL_TRIANGLES, 0, m_positions.size());



	// Release the vertex attribute array
	glDisableVertexAttribArray( positionLocation );
	glDisableVertexAttribArray( colorLocation );

}

CubeRenderable::~CubeRenderable()
{
    glcheck(glDeleteBuffers(1, &m_vBuffer));
	glcheck(glDeleteBuffers(1, &m_cBuffer));

}
