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

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>

struct PiecePose {
  glm::vec3 position{0.0f};
  glm::vec3 rotationDegrees{0.0f};
};

struct OrbitCameraState {
  glm::vec3 center = glm::vec3(0.0f);
  glm::quat orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
  float distance = 1.0f;
  bool orthographic = false;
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

    glGenVertexArrays(1, &vaoId);
    glBindVertexArray(vaoId);

    glGenBuffers(1, &vertexBufferId);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferId);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices.data(),
                 GL_STATIC_DRAW);

    glEnableVertexAttribArray(mgl::Mesh::POSITION);
    glVertexAttribPointer(mgl::Mesh::POSITION, 3, GL_FLOAT, GL_FALSE,
                          sizeof(Vertex),
                          reinterpret_cast<void *>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(mgl::Mesh::NORMAL);
    glVertexAttribPointer(mgl::Mesh::NORMAL, 3, GL_FLOAT, GL_FALSE,
                          sizeof(Vertex),
                          reinterpret_cast<void *>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(mgl::Mesh::TEXCOORD);
    glVertexAttribPointer(
        mgl::Mesh::TEXCOORD, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
        reinterpret_cast<void *>(offsetof(Vertex, texcoord)));

    glGenBuffers(1, &indexBufferId);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferId);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices.data(),
                 GL_STATIC_DRAW);
    glBindVertexArray(0);
  }

  ~TabletopMesh() override {
    if (glfwGetCurrentContext() != nullptr) {
      glDeleteBuffers(1, &indexBufferId);
      glDeleteBuffers(1, &vertexBufferId);
      glDeleteVertexArrays(1, &vaoId);
    }
  }

  TabletopMesh(const TabletopMesh &) = delete;
  TabletopMesh &operator=(const TabletopMesh &) = delete;

  void draw() override {
    glBindVertexArray(vaoId);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
  }

private:
  struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texcoord;
  };

  GLuint vaoId = 0;
  GLuint vertexBufferId = 0;
  GLuint indexBufferId = 0;
};

////////////////////////////////////////////////////////////////////////// MYAPP

class MyApp : public mgl::App {
public:
  void initCallback(GLFWwindow *win) override;
  void displayCallback(GLFWwindow *win, double elapsed) override;
  void windowSizeCallback(GLFWwindow *win, int width, int height) override;
  void windowFocusCallback(GLFWwindow *win, int focused) override;
  void keyCallback(GLFWwindow *win, int key, int scancode, int action,
                   int mods) override;
  void cursorCallback(GLFWwindow *win, double xpos, double ypos) override;
  void mouseButtonCallback(GLFWwindow *win, int button, int action,
                           int mods) override;
  void scrollCallback(GLFWwindow *win, double xoffset, double yoffset) override;

private:
  const GLuint uboBindingPoint = 0;

  std::unique_ptr<mgl::ShaderProgram> shaders;
  std::unique_ptr<mgl::Camera> camera;
  std::array<OrbitCameraState, 2> cameraStates;
  std::size_t activeCamera = 0;
  GLint modelMatrixId = -1;
  GLint baseColorId = -1;
  std::array<std::unique_ptr<mgl::Mesh>, 7> pickagramMeshes;
  std::array<PiecePose, 7> squareLayout{};
  std::array<PiecePose, 7> snailLayout{};
  std::array<mgl::SceneNode *, 7> pieceNodes{};
  float animationProgress = 0.0f;
  const float animationDuration = 3.0f;
  const std::array<glm::vec3, 7> pickagramColors = {
      glm::vec3(0.18f, 0.35f, 0.9f),
      glm::vec3(0.85f, 0.18f, 0.18f),
      glm::vec3(0.18f, 0.85f, 0.18f),
      glm::vec3(0.85f, 0.85f, 0.18f),
      glm::vec3(0.18f, 0.85f, 0.85f),
      glm::vec3(0.85f, 0.18f, 0.85f),
      glm::vec3(0.5f, 0.5f, 0.5f) };
  std::unique_ptr<mgl::SceneNode> sceneRoot;
  mgl::SceneNode *tabletopNode = nullptr;
  std::unique_ptr<TabletopMesh> tabletopMesh;
  bool tabletopDragging = false;
  bool cameraDragging = false;
  const float orbitSensitivity = 0.005f;
  const float zoomSensitivity = 0.12f;
  const float minCameraDistance = 0.12f;
  const float maxCameraDistance = 5.0f;
  double lastCursorX = 0.0;
  double lastCursorY = 0.0;
  float tabletopDragSpeed = 0.0025f;

  void createMeshes();
  void createShaderPrograms();
  void createCamera();
  void updateCameraView();
  void orbitCamera(double deltaX, double deltaY);
  void createSceneGraph();
  void defineLayouts();
  glm::quat quaternionFromEuler(const glm::vec3 &rotationDegrees);
  void updateAnimation(GLFWwindow *win, double elapsed);
  void applyAnimationPose();
  void updateProjection(int width, int height);
  void drawScene();
};

///////////////////////////////////////////////////////////////////////// MESHES

void MyApp::createMeshes() {
  const std::string meshDir = "assets/";
  const std::array<std::string, 7> meshFiles = {
      "01_large_triangle.obj",
      "02_large_triangle.obj",
      "03_parallelogram.obj",
      "04_small_triangle.obj",
      "05_square.obj",
      "06_small_triangle.obj",
      "07_medium_triangle.obj",
  };

  for (std::size_t i = 0; i < pickagramMeshes.size(); ++i) {
    pickagramMeshes[i] = std::make_unique<mgl::Mesh>();
    pickagramMeshes[i]->joinIdenticalVertices();
    pickagramMeshes[i]->create(meshDir + meshFiles[i]);
  }
}

///////////////////////////////////////////////////////////////////////// SHADER

void MyApp::createShaderPrograms() {
  shaders = std::make_unique<mgl::ShaderProgram>();
  shaders->addShader(GL_VERTEX_SHADER, "src/scene-vert.glsl");
  shaders->addShader(GL_FRAGMENT_SHADER, "src/scene-frag.glsl");

  shaders->addAttribute(mgl::POSITION_ATTRIBUTE, mgl::Mesh::POSITION);
  if (pickagramMeshes.front()->hasNormals()) {
    shaders->addAttribute(mgl::NORMAL_ATTRIBUTE, mgl::Mesh::NORMAL);
  }
  if (pickagramMeshes.front()->hasTexcoords()) {
    shaders->addAttribute(mgl::TEXCOORD_ATTRIBUTE, mgl::Mesh::TEXCOORD);
  }

  shaders->addUniform(mgl::MODEL_MATRIX);
  shaders->addUniform("BaseColor");
  shaders->addUniformBlock(mgl::CAMERA_BLOCK, uboBindingPoint);
  shaders->create();

  modelMatrixId = shaders->Uniforms[mgl::MODEL_MATRIX].index;
  baseColorId = shaders->Uniforms["BaseColor"].index;
}

///////////////////////////////////////////////////////////////////////// CAMERA

void MyApp::createCamera() {
  camera = std::make_unique<mgl::Camera>(uboBindingPoint);

  cameraStates[0].center = glm::vec3(0.0f, -0.1525f, 0.0f);
  cameraStates[0].distance = 0.36f;
  cameraStates[0].orientation =
      glm::angleAxis(glm::radians(45.0f), glm::vec3(0.0f, 1.0f, 0.0f)) *
      glm::angleAxis(glm::radians(-50.0f), glm::vec3(1.0f, 0.0f, 0.0f));

  cameraStates[1].center = glm::vec3(0.01303375f, -0.1355f, 0.0f);
  cameraStates[1].distance = 0.42f;
  cameraStates[1].orientation =
      glm::angleAxis(glm::radians(10.0f), glm::vec3(0.0f, 1.0f, 0.0f)) *
      glm::angleAxis(glm::radians(-10.0f), glm::vec3(1.0f, 0.0f, 0.0f));

  activeCamera = 0;
  updateCameraView();
}

void MyApp::updateCameraView() {
  if (!camera) {
    return;
  }

  const OrbitCameraState &state = cameraStates[activeCamera];
  const glm::vec3 offset =
      state.orientation * glm::vec3(0.0f, 0.0f, state.distance);
  const glm::vec3 eye = state.center + offset;
  const glm::vec3 up = state.orientation * glm::vec3(0.0f, 1.0f, 0.0f);
  camera->setViewMatrix(glm::lookAt(eye, state.center, up));
}

void MyApp::orbitCamera(double deltaX, double deltaY) {
  OrbitCameraState &state = cameraStates[activeCamera];
  const glm::quat horizontalRotation = glm::angleAxis(
      -static_cast<float>(deltaX) * orbitSensitivity,
      glm::vec3(0.0f, 1.0f, 0.0f));
  const glm::quat verticalRotation = glm::angleAxis(
      -static_cast<float>(deltaY) * orbitSensitivity,
      glm::vec3(1.0f, 0.0f, 0.0f));

  // Left multiplication uses world Y; right multiplication uses local X.
  state.orientation = glm::normalize(
      horizontalRotation * state.orientation * verticalRotation);
  updateCameraView();
}

void MyApp::updateProjection(int width, int height) {
  if (!camera || width <= 0 || height <= 0) {
    return;
  }

  const OrbitCameraState &state = cameraStates[activeCamera];
  const float aspect = static_cast<float>(width) /
                       static_cast<float>(height);
  constexpr float fieldOfView = glm::radians(30.0f);
  const float orthographicHalfHeight =
      state.distance * glm::tan(fieldOfView * 0.5f);
  const glm::mat4 projection = state.orthographic
                                   ? glm::ortho(-orthographicHalfHeight * aspect,
                                                orthographicHalfHeight * aspect,
                                                -orthographicHalfHeight,
                                                orthographicHalfHeight,
                                                0.01f, 10.0f)
                                   : glm::perspective(fieldOfView, aspect, 0.01f,
                                                      10.0f);
  camera->setProjectionMatrix(projection);
}

void MyApp::drawScene() {
  if (sceneRoot != nullptr) {
    sceneRoot->draw();
  }
}

/////////////////////////////////////////////////////////////////////// INPUT

void MyApp::keyCallback(GLFWwindow *win, int key, int scancode [[maybe_unused]],
                        int action, int mods [[maybe_unused]]) {
  if (action != GLFW_PRESS) {
    return;
  }

  if (key == GLFW_KEY_C) {
    activeCamera = (activeCamera + 1) % cameraStates.size();
    glfwGetCursorPos(win, &lastCursorX, &lastCursorY);
    updateCameraView();
  } else if (key == GLFW_KEY_P) {
    cameraStates[activeCamera].orthographic =
        !cameraStates[activeCamera].orthographic;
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
  if (button == GLFW_MOUSE_BUTTON_LEFT) {
    tabletopDragging = action == GLFW_PRESS;
  } else if (button == GLFW_MOUSE_BUTTON_RIGHT) {
    cameraDragging = action == GLFW_PRESS;
  } else {
    return;
  }

  glfwGetCursorPos(win, &lastCursorX, &lastCursorY);
}

void MyApp::scrollCallback(GLFWwindow *win, double xoffset [[maybe_unused]],
                           double yoffset) {
  OrbitCameraState &state = cameraStates[activeCamera];
  const float zoomFactor =
      std::exp(-static_cast<float>(yoffset) * zoomSensitivity);
  state.distance = std::clamp(state.distance * zoomFactor,
                              minCameraDistance, maxCameraDistance);
  updateCameraView();

  int width = 0;
  int height = 0;
  glfwGetFramebufferSize(win, &width, &height);
  updateProjection(width, height);
}

void MyApp::windowFocusCallback(GLFWwindow *win, int focused) {
  if (focused == GLFW_FALSE) {
    tabletopDragging = false;
    cameraDragging = false;
  }
  glfwGetCursorPos(win, &lastCursorX, &lastCursorY);
}

void MyApp::cursorCallback(GLFWwindow *win [[maybe_unused]], double xpos,
                           double ypos) {
  const double deltaX = xpos - lastCursorX;
  const double deltaY = ypos - lastCursorY;
  lastCursorX = xpos;
  lastCursorY = ypos;

  if (camera == nullptr) {
    return;
  }
  if (cameraDragging) {
    orbitCamera(deltaX, deltaY);
    return;
  }
  if (!tabletopDragging || tabletopNode == nullptr) {
    return;
  }

  const glm::mat4 inverseView = glm::inverse(camera->getViewMatrix());
  const glm::vec3 right = glm::normalize(glm::vec3(inverseView[0]));
  const glm::vec3 front = glm::normalize(-glm::vec3(inverseView[2]));

  glm::mat4 tabletopMatrix = tabletopNode->localMatrix();
  glm::vec3 translation = glm::vec3(tabletopMatrix[3]);
  translation += tabletopDragSpeed *
                 (static_cast<float>(deltaX) * right -
                  static_cast<float>(deltaY) * front);
  tabletopMatrix[3] = glm::vec4(translation, 1.0f);
  tabletopNode->setLocalMatrix(tabletopMatrix);
}

//////////////////////////////////////////////////////////////////// SCENE GRAPH

void MyApp::createSceneGraph() {
  sceneRoot = std::make_unique<mgl::SceneNode>();
  tabletopMesh = std::make_unique<TabletopMesh>();

  std::unique_ptr<mgl::SceneNode> tabletop = std::make_unique<mgl::SceneNode>(
      tabletopMesh.get(), shaders.get(), modelMatrixId, baseColorId,
      glm::vec3(0.28f, 0.20f, 0.12f));
  tabletop->setLocalMatrix(
      glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -0.18f, 0.0f)));
  tabletopNode = tabletop.get();
  mgl::SceneNode *pickagramNode = tabletop->addChild(std::make_unique<mgl::SceneNode>());
  sceneRoot->addChild(std::move(tabletop));

  for (std::size_t i = 0; i < pickagramMeshes.size(); ++i) {
    std::unique_ptr<mgl::SceneNode> piece = std::make_unique<mgl::SceneNode>(
        pickagramMeshes[i].get(), shaders.get(), modelMatrixId, baseColorId,
        pickagramColors[i]);

    pieceNodes[i] = pickagramNode->addChild(std::move(piece));
  }

  defineLayouts();
  applyAnimationPose();
}

//////////////////////////////////////////////////////////////////////// LAYOUTS

void MyApp::defineLayouts() {
  // Same order as meshFiles. Positions are relative to the tabletop.
  // Degrees use T * Rz * Ry * Rx; the OBJ origins differ between pieces.
  // Shared Y origin keeps the tapered edges aligned in 3D, not just in XZ.
  squareLayout = {{
      {glm::vec3(-0.025821f, 0.027500f, 0.000000f),
       glm::vec3(0.0f, 0.0f, 0.0f)},
      {glm::vec3(0.000000f, 0.027500f, 0.025821f),
       glm::vec3(0.0f, 180.0f, 0.0f)},
      {glm::vec3(-0.009468f, 0.027500f, -0.031718f),
       glm::vec3(180.0f, 0.0f, 0.0f)},
      {glm::vec3(0.000000f, 0.027500f, -0.014200f),
       glm::vec3(180.0f, 0.0f, 0.0f)},
      {glm::vec3(0.019960f, 0.027500f, 0.000000f),
       glm::vec3(0.0f, 0.0f, 0.0f)},
      {glm::vec3(0.035785f, 0.027500f, 0.022250f),
       glm::vec3(0.0f, 0.0f, 0.0f)},
      {glm::vec3(0.029018f, 0.027500f, -0.029018f),
       glm::vec3(180.0f, 0.0f, 0.0f)}
  }};

  // Reference silhouette in XY: diamond shell, triangular tail,
  // parallelogram body, small triangular foot and neck, square head.
  // All pieces share the same depth plane; rotations are in degrees.
  snailLayout = {{
      {glm::vec3(-0.018679f, 0.044500f, 0.000000f),
       glm::vec3(90.0f, 0.0f, -180.0f)},
      {glm::vec3(0.018679f, 0.044500f, 0.000000f),
       glm::vec3(90.0f, 0.0f, 90.0f)},
      {glm::vec3(0.053968f, 0.012782f, 0.000000f),
       glm::vec3(-90.0f, 0.0f, -180.0f)},
      {glm::vec3(0.022250f, 0.008050f, 0.000000f),
       glm::vec3(90.0f, 0.0f, 0.0f)},
      {glm::vec3(0.074886149f, 0.048818652f, 0.000000f),
       glm::vec3(90.0f, 0.0f, -135.0f)},
      {glm::vec3(0.079429310f, 0.021895561f, 0.000000f),
       glm::vec3(90.0f, 0.0f, -135.0f)},
      {glm::vec3(-0.031466252f, 0.009571397f, 0.000000f),
       glm::vec3(90.0f, 0.0f, 135.0f)}
  }};
}

glm::quat MyApp::quaternionFromEuler(const glm::vec3 &rotationDegrees) {
  const glm::vec3 angles = glm::radians(rotationDegrees);
  const glm::quat rotationX = glm::angleAxis(
      angles.x, glm::vec3(1.0f, 0.0f, 0.0f));
  const glm::quat rotationY = glm::angleAxis(
      angles.y, glm::vec3(0.0f, 1.0f, 0.0f));
  const glm::quat rotationZ = glm::angleAxis(
      angles.z, glm::vec3(0.0f, 0.0f, 1.0f));

  // Match the layout convention: T * Rz * Ry * Rx.
  return glm::normalize(rotationZ * rotationY * rotationX);
}

void MyApp::updateAnimation(GLFWwindow *win, double elapsed) {
  float direction = 0.0f;
  if (glfwGetWindowAttrib(win, GLFW_FOCUSED) == GLFW_TRUE) {
    if (glfwGetKey(win, GLFW_KEY_RIGHT) == GLFW_PRESS) {
      direction += 1.0f;
    }
    if (glfwGetKey(win, GLFW_KEY_LEFT) == GLFW_PRESS) {
      direction -= 1.0f;
    }
  }

  animationProgress = std::clamp(
      animationProgress +
          direction * static_cast<float>(elapsed) / animationDuration,
      0.0f, 1.0f);
  applyAnimationPose();
}

void MyApp::applyAnimationPose() {
  for (std::size_t i = 0; i < pieceNodes.size(); ++i) {
    const PiecePose &squarePose = squareLayout[i];
    const PiecePose &snailPose = snailLayout[i];
    const glm::quat squareRotation =
        quaternionFromEuler(squarePose.rotationDegrees);
    const glm::quat snailRotation =
        quaternionFromEuler(snailPose.rotationDegrees);

    const glm::vec3 position = glm::mix(
        squarePose.position, snailPose.position, animationProgress);
    const glm::quat rotation = glm::normalize(glm::slerp(
        squareRotation, snailRotation, animationProgress));
    const glm::mat4 translation =
        glm::translate(glm::mat4(1.0f), position);
    pieceNodes[i]->setLocalMatrix(translation * glm::mat4_cast(rotation));
  }
}

////////////////////////////////////////////////////////////////////// CALLBACKS

void MyApp::displayCallback(GLFWwindow *win, double elapsed) {
  updateAnimation(win, elapsed);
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
  engine.setWindow(800, 600, "Pickagram", 0, 1);
  engine.init();
  engine.run();
  return EXIT_SUCCESS;
}

////////////////////////////////////////////////////////////////////////////////
