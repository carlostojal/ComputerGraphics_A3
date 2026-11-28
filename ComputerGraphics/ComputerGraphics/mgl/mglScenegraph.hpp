
////////////////////////////////////////////////////////////////////////////////
//
// Scene Management Class
//
// Copyright (c)2022-26 by Carlos Martinho
//
////////////////////////////////////////////////////////////////////////////////

#ifndef MGL_SCENEGRAPH_HPP
#define MGL_SCENEGRAPH_HPP

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <memory>
#include <vector>

#include "./mglGL.hpp"
#include "./mglShader.hpp"

namespace mgl {

class IDrawable;

////////////////////////////////////////////////////////////////////// IDrawable

class IDrawable {
public:
  virtual ~IDrawable() = default;
  virtual void draw(void) = 0;
};

///////////////////////////////////////////////////////////////////// SceneNode

class SceneNode {
public:
  SceneNode(IDrawable *drawable = nullptr, ShaderProgram *shader = nullptr,
			GLint modelMatrixId = -1, GLint colorId = -1,
			const glm::vec3 &color = glm::vec3(1.0f))
	  : Drawable(drawable), Shader(shader), ModelMatrixId(modelMatrixId),
		ColorId(colorId), Color(color) {}

  SceneNode(const SceneNode &) = delete;
  SceneNode &operator=(const SceneNode &) = delete;

  void setLocalMatrix(const glm::mat4 &matrix) { LocalMatrix = matrix; }
  const glm::mat4 &localMatrix() const { return LocalMatrix; }

  SceneNode *addChild(std::unique_ptr<SceneNode> child) {
	SceneNode *childPointer = child.get();
	Children.push_back(std::move(child));
	return childPointer;
  }

  void draw(const glm::mat4 &parentMatrix = glm::mat4(1.0f)) const {
	const glm::mat4 worldMatrix = parentMatrix * LocalMatrix;

	if (Drawable != nullptr) {
	  if (Shader != nullptr) {
		Shader->bind();
	  }

	  if (ModelMatrixId >= 0) {
		glUniformMatrix4fv(ModelMatrixId, 1, GL_FALSE,
						   glm::value_ptr(worldMatrix));
	  }
	  if (ColorId >= 0) {
		glUniform3fv(ColorId, 1, glm::value_ptr(Color));
	  }

	  Drawable->draw();

	  if (Shader != nullptr) {
		Shader->unbind();
	  }
	}

	for (const auto &child : Children) {
	  child->draw(worldMatrix);
	}
  }

private:
  IDrawable *Drawable = nullptr;
  ShaderProgram *Shader = nullptr;
  GLint ModelMatrixId = -1;
  GLint ColorId = -1;
  glm::vec3 Color = glm::vec3(1.0f);
  glm::mat4 LocalMatrix = glm::mat4(1.0f);
  std::vector<std::unique_ptr<SceneNode>> Children;
};

////////////////////////////////////////////////////////////////////////////////
} // namespace mgl

#endif /* MGL_SCENEGRAPH_HPP */
