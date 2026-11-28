////////////////////////////////////////////////////////////////////////////////
//
//  Loading meshes from external files
//
// Copyright (c) 2023-26 by Carlos Martinho
//
// INTRODUCES:
// MODEL DATA, ASSIMP, mglMesh.hpp
//
////////////////////////////////////////////////////////////////////////////////

#include "../mgl/mgl.hpp" // IWYU pragma: keep

#include <glm/gtc/quaternion.hpp>

#include <array>
#include <cstddef>
#include <memory>

struct OrbitCameraState {
  glm::vec3 Center = glm::vec3(0.0f);
  glm::quat Orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
  float Distance = 1.0f;
  bool Orthographic = false;
  float OrthographicScale = 1.0f;
};

class TabletopMesh final : public mgl::IDrawable {
public:
  TabletopMesh() {
    constexpr std::array<Vertex, 4> vertices = {
        Vertex{{-0.6f, 0.0f, -0.6f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f}},
        Vertex{{0.6f, 0.0f, -0.6f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
        Vertex{{0.6f, 0.0f, 0.6f}, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f}},
        Vertex{{-0.6f, 0.0f, 0.6f}, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f}}};
    constexpr std::array<GLuint, 6> indices = {0, 2, 1, 0, 3, 2};

    glGenVertexArrays(1, &VaoId);
    glBindVertexArray(VaoId);

    glGenBuffers(1, &VertexBufferId);
    glBindBuffer(GL_ARRAY_BUFFER, VertexBufferId);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices.data(),
                 GL_STATIC_DRAW);

    glEnableVertexAttribArray(mgl::Mesh::POSITION);
    glVertexAttribPointer(mgl::Mesh::POSITION, 3, GL_FLOAT, GL_FALSE,
                          sizeof(Vertex),
                          reinterpret_cast<void *>(offsetof(Vertex, Position)));
    glEnableVertexAttribArray(mgl::Mesh::NORMAL);
    glVertexAttribPointer(mgl::Mesh::NORMAL, 3, GL_FLOAT, GL_FALSE,
                          sizeof(Vertex),
                          reinterpret_cast<void *>(offsetof(Vertex, Normal)));
    glEnableVertexAttribArray(mgl::Mesh::TEXCOORD);
    glVertexAttribPointer(
        mgl::Mesh::TEXCOORD, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
        reinterpret_cast<void *>(offsetof(Vertex, Texcoord)));

    glGenBuffers(1, &IndexBufferId);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IndexBufferId);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices.data(),
                 GL_STATIC_DRAW);
    glBindVertexArray(0);
  }

  ~TabletopMesh() override {
    if (glfwGetCurrentContext() != nullptr) {
      glDeleteBuffers(1, &IndexBufferId);
      glDeleteBuffers(1, &VertexBufferId);
      glDeleteVertexArrays(1, &VaoId);
    }
  }

  TabletopMesh(const TabletopMesh &) = delete;
  TabletopMesh &operator=(const TabletopMesh &) = delete;

  void draw() override {
    glBindVertexArray(VaoId);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
  }

private:
  struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 Texcoord;
  };

  GLuint VaoId = 0;
  GLuint VertexBufferId = 0;
  GLuint IndexBufferId = 0;
};

////////////////////////////////////////////////////////////////////////// MYAPP

class MyApp : public mgl::App {
public:
  void initCallback(GLFWwindow *win) override;
  void displayCallback(GLFWwindow *win, double elapsed) override;
  void windowSizeCallback(GLFWwindow *win, int width, int height) override;
  void keyCallback(GLFWwindow *win, int key, int scancode, int action,
                   int mods) override;
  void cursorCallback(GLFWwindow *win, double xpos, double ypos) override;
  void mouseButtonCallback(GLFWwindow *win, int button, int action,
                           int mods) override;

private:
  const GLuint UBO_BP = 0;

  std::unique_ptr<mgl::ShaderProgram> Shaders;
  std::unique_ptr<mgl::Camera> Camera;
  std::array<OrbitCameraState, 2> CameraStates;
  std::size_t ActiveCamera = 0;
  GLint ModelMatrixId = -1;
  GLint BaseColorId = -1;
  std::array<std::unique_ptr<mgl::Mesh>, 7> PickagramMeshes; //todo: rewrite to 7
  const std::array<glm::vec3, 7> PickagramColors = { //todo: add more colors up to 7
      glm::vec3(0.18f, 0.35f, 0.9f),
      glm::vec3(0.85f, 0.18f, 0.18f),
      glm::vec3(0.18f, 0.85f, 0.18f),
      glm::vec3(0.85f, 0.85f, 0.18f),
      glm::vec3(0.18f, 0.85f, 0.85f),
      glm::vec3(0.85f, 0.18f, 0.85f),
      glm::vec3(0.5f, 0.5f, 0.5f) };
  std::unique_ptr<mgl::SceneNode> SceneRoot;
  mgl::SceneNode *TabletopNode = nullptr;
  std::unique_ptr<TabletopMesh> Tabletop;
  bool TabletopDragging = false;
  double LastCursorX = 0.0;
  double LastCursorY = 0.0;
  float TabletopDragSpeed = 0.0025f;

  void createMeshes();
  void createShaderPrograms();
  void createCamera();
  void updateCameraView();
  void createSceneGraph();
  void updateProjection(int width, int height);
  void drawScene();
};

///////////////////////////////////////////////////////////////////////// MESHES

void MyApp::createMeshes() {
  const std::string meshDir = "assets/";
  const std::array<std::string, 7> meshFiles = { //todo: rewrite to 7 elements
      // "cube.obj",
      // "cube.obj"
      "01_large_triangle.obj",
      "02_large_triangle.obj",
      "03_parallelogram.obj",
      "04_small_triangle.obj",
      "05_square.obj",
      "06_small_triangle.obj",
      "07_medium_triangle.obj",
  };

  for (std::size_t i = 0; i < PickagramMeshes.size(); ++i) {
    PickagramMeshes[i] = std::make_unique<mgl::Mesh>();
    PickagramMeshes[i]->joinIdenticalVertices();
    PickagramMeshes[i]->create(meshDir + meshFiles[i]);
  }
}

///////////////////////////////////////////////////////////////////////// SHADER

void MyApp::createShaderPrograms() {
  Shaders = std::make_unique<mgl::ShaderProgram>();
  Shaders->addShader(GL_VERTEX_SHADER, "src/scene-vert.glsl");
  Shaders->addShader(GL_FRAGMENT_SHADER, "src/scene-frag.glsl");

  Shaders->addAttribute(mgl::POSITION_ATTRIBUTE, mgl::Mesh::POSITION);
  if (PickagramMeshes.front()->hasNormals()) {
    Shaders->addAttribute(mgl::NORMAL_ATTRIBUTE, mgl::Mesh::NORMAL);
  }
  if (PickagramMeshes.front()->hasTexcoords()) {
    Shaders->addAttribute(mgl::TEXCOORD_ATTRIBUTE, mgl::Mesh::TEXCOORD);
  }

  Shaders->addUniform(mgl::MODEL_MATRIX);
  Shaders->addUniform("BaseColor");
  Shaders->addUniformBlock(mgl::CAMERA_BLOCK, UBO_BP);
  Shaders->create();

  ModelMatrixId = Shaders->Uniforms[mgl::MODEL_MATRIX].index;
  BaseColorId = Shaders->Uniforms["BaseColor"].index;
}

///////////////////////////////////////////////////////////////////////// CAMERA

void MyApp::createCamera() {
  Camera = std::make_unique<mgl::Camera>(UBO_BP);

  CameraStates[0].Center = glm::vec3(0.0f, 0.15f, 0.0f);
  CameraStates[0].Distance = 1.35f;
  CameraStates[0].Orientation =
      glm::angleAxis(glm::radians(45.0f), glm::vec3(0.0f, 1.0f, 0.0f)) *
      glm::angleAxis(glm::radians(-25.0f), glm::vec3(1.0f, 0.0f, 0.0f));

  CameraStates[1].Center = glm::vec3(0.15f, 0.35f, 0.0f);
  CameraStates[1].Distance = 1.65f;
  CameraStates[1].Orientation =
      glm::angleAxis(glm::radians(-45.0f), glm::vec3(0.0f, 1.0f, 0.0f)) *
      glm::angleAxis(glm::radians(-35.0f), glm::vec3(1.0f, 0.0f, 0.0f));

  ActiveCamera = 0;
  updateCameraView();
}

void MyApp::updateCameraView() {
  if (!Camera) {
    return;
  }

  const OrbitCameraState &state = CameraStates[ActiveCamera];
  const glm::vec3 offset =
      state.Orientation * glm::vec3(0.0f, 0.0f, state.Distance);
  const glm::vec3 eye = state.Center + offset;
  Camera->setViewMatrix(
      glm::lookAt(eye, state.Center, glm::vec3(0.0f, 1.0f, 0.0f)));
}

void MyApp::updateProjection(int width, int height) {
  if (!Camera || width <= 0 || height <= 0) {
    return;
  }

  const OrbitCameraState &state = CameraStates[ActiveCamera];
  const float aspect = static_cast<float>(width) /
                       static_cast<float>(height);
  constexpr float fieldOfView = glm::radians(30.0f);
  const float orthographicHalfHeight =
      state.Distance * glm::tan(fieldOfView * 0.5f) * state.OrthographicScale;
  const glm::mat4 projection = state.Orthographic
                                   ? glm::ortho(-orthographicHalfHeight * aspect,
                                                orthographicHalfHeight * aspect,
                                                -orthographicHalfHeight,
                                                orthographicHalfHeight,
                                                0.01f, 10.0f)
                                   : glm::perspective(fieldOfView, aspect, 0.01f,
                                                      10.0f);
  Camera->setProjectionMatrix(projection);
}

void MyApp::drawScene() {
  if (SceneRoot != nullptr) {
    SceneRoot->draw();
  }
}

/////////////////////////////////////////////////////////////////////// INPUT

void MyApp::keyCallback(GLFWwindow *win, int key, int scancode [[maybe_unused]],
                        int action, int mods [[maybe_unused]]) {
  if (action != GLFW_PRESS) {
    return;
  }

  if (key == GLFW_KEY_C) {
    ActiveCamera = (ActiveCamera + 1) % CameraStates.size();
    updateCameraView();
  } else if (key == GLFW_KEY_P) {
    CameraStates[ActiveCamera].Orthographic =
        !CameraStates[ActiveCamera].Orthographic;
  } else {
    return;
  }

  int width = 0;
  int height = 0;
  glfwGetFramebufferSize(win, &width, &height);
  updateProjection(width, height);
}

void MyApp::mouseButtonCallback(GLFWwindow *win, int button, int action,
                                 int mods [[maybe_unused]]) {
  if (button != GLFW_MOUSE_BUTTON_LEFT) {
    return;
  }

  if (action == GLFW_PRESS) {
    TabletopDragging = true;
    glfwGetCursorPos(win, &LastCursorX, &LastCursorY);
  } else if (action == GLFW_RELEASE) {
    TabletopDragging = false;
  }
}

void MyApp::cursorCallback(GLFWwindow *win [[maybe_unused]], double xpos,
                           double ypos) {
  if (!TabletopDragging || TabletopNode == nullptr || Camera == nullptr) {
    LastCursorX = xpos;
    LastCursorY = ypos;
    return;
  }

  const double deltaX = xpos - LastCursorX;
  const double deltaY = ypos - LastCursorY;
  LastCursorX = xpos;
  LastCursorY = ypos;

  const glm::mat4 inverseView = glm::inverse(Camera->getViewMatrix());
  const glm::vec3 right = glm::normalize(glm::vec3(inverseView[0]));
  const glm::vec3 front = glm::normalize(-glm::vec3(inverseView[2]));

  glm::mat4 tabletopMatrix = TabletopNode->localMatrix();
  glm::vec3 translation = glm::vec3(tabletopMatrix[3]);
  translation += TabletopDragSpeed *
                 (static_cast<float>(deltaX) * right -
                  static_cast<float>(deltaY) * front);
  tabletopMatrix[3] = glm::vec4(translation, 1.0f);
  TabletopNode->setLocalMatrix(tabletopMatrix);
}

//////////////////////////////////////////////////////////////////// SCENE GRAPH

void MyApp::createSceneGraph() {
  SceneRoot = std::make_unique<mgl::SceneNode>();
  Tabletop = std::make_unique<TabletopMesh>();

  auto tabletop = std::make_unique<mgl::SceneNode>(
      Tabletop.get(), Shaders.get(), ModelMatrixId, BaseColorId,
      glm::vec3(0.28f, 0.20f, 0.12f));
  tabletop->setLocalMatrix(
      glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -0.18f, 0.0f)));
  TabletopNode = tabletop.get();
  auto *pickagramNode = tabletop->addChild(std::make_unique<mgl::SceneNode>());
  SceneRoot->addChild(std::move(tabletop));

  constexpr std::array<glm::vec3, 7> basePositions = {
      glm::vec3(-0.18f, 0.24f, 0.0f), glm::vec3(0.0f, 0.34f, 0.0f),
      glm::vec3(0.14f, 0.06f, 0.0f),  glm::vec3(-0.05f, 0.08f, 0.0f),
      glm::vec3(0.16f, 0.18f, 0.0f),  glm::vec3(0.27f, 0.27f, 0.0f),
      glm::vec3(0.23f, -0.02f, 0.0f)};

  for (std::size_t i = 0; i < PickagramMeshes.size(); ++i) {
    auto piece = std::make_unique<mgl::SceneNode>(
        PickagramMeshes[i].get(), Shaders.get(), ModelMatrixId, BaseColorId,
        PickagramColors[i]);

    piece->setLocalMatrix(glm::translate(
        glm::mat4(1.0f), basePositions[i]));
    pickagramNode->addChild(std::move(piece));
  }
}

////////////////////////////////////////////////////////////////////// CALLBACKS

void MyApp::displayCallback(GLFWwindow *win [[maybe_unused]],
                            double elapsed [[maybe_unused]]) {
  drawScene();
}

void MyApp::initCallback(GLFWwindow *win [[maybe_unused]]) {
  createMeshes();
  createShaderPrograms(); // after mesh;
  createSceneGraph();
  createCamera();

  int width = 0;
  int height = 0;
  glfwGetFramebufferSize(win, &width, &height);
  updateProjection(width, height);
}

void MyApp::windowSizeCallback(GLFWwindow *win [[maybe_unused]], int width,
                               int height) {
  updateProjection(width, height);
}

/////////////////////////////////////////////////////////////////////////// MAIN

int main() {

  mgl::Engine &engine = mgl::Engine::getInstance();
  engine.setApp(std::make_unique<MyApp>());
#ifdef __APPLE__
  engine.setOpenGL(4, 1);
#else
  engine.setOpenGL(4, 6);
#endif
  engine.setWindow(800, 600, "Mesh Loader", 0, 1);
  engine.init();
  engine.run();
  return EXIT_SUCCESS;
}

////////////////////////////////////////////////////////////////////////////////
