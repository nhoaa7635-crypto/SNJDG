#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <memory>
#include <string>

// 前向声明Planet类
class Planet;

class Camera {
public:
  enum class Mode { COMPRESSED, REALISTIC };

  Camera(int width, int height);

  // frame update
  void update(double dt);

  // input
  void onMouseMove(double x, double y);
  void onMouseScroll(double yoffset);
  void onMouseButton(int button, int action);
  void onKey(int key, int action);

  // focus / fly / follow
  void setFocus(const glm::dvec3 &worldPos, double radius = 1.0);
  void flyTo(const glm::dvec3 &worldPos, double targetDistance, double durationSec = 1.5);
  void setFollowTarget(std::shared_ptr<Planet> planet);
  void clearFollowTarget();
  bool isFollowing() const { return followTarget != nullptr; }
  std::string getFollowTargetName() const;

  void setMode(Mode m);
  Mode getMode() const { return mode_; }

  // projection / view
  glm::dmat4 viewMatrix() const;
  glm::dmat4 projMatrix() const;

  // utility
  glm::dvec3 worldRayFromScreen(double sx, double sy) const; // normalized direction
  glm::dvec3 getPosition() const;
  glm::dvec3 getForward() const;
  glm::dvec3 getTarget() const { return focusPos; }
  float getDistance() const { return static_cast<float>(distance); }
  void setDistance(float dist) { targetDistance = static_cast<double>(dist); }

  // tuning params (public for quick tuning)
  double baseDistance = 1.0;     // game units (for compressed mode math)
  double zoomExp = 1.08;         // per-scroll-step multiplier in exponential zoom
  double minDistance = 1e-3;
  double maxDistance = 1e12;
  double mouseRotateSpeed = 0.25;
  double mousePanSpeed = 1.0;
  double keyboardMoveSpeed = 10.0;

private:
  // internal state
  int width_, height_;
  Mode mode_ = Mode::COMPRESSED;

  // camera state in spherical around focus (using doubles)
  glm::dvec3 focusPos = glm::dvec3(0.0);
  double distance = 1000.0; // current distance from focus (game units)
  glm::dquat orientation = glm::dquat(1.0, 0.0, 0.0, 0.0); // camera orientation (world->camera)
  glm::dvec3 pos = glm::dvec3(0.0);

  // target (for smoothing)
  double targetDistance = 1000.0;
  glm::dquat targetOrientation;
  glm::dvec3 targetFocusPos;

  // smoothing velocities (critically damped spring)
  double distanceVelocity = 0.0;
  glm::dvec3 focusVelocity = glm::dvec3(0.0);
  glm::dvec3 inertialPan = glm::dvec3(0.0);

  // mouse state
  double lastMouseX = 0.0, lastMouseY = 0.0;
  bool hasLastMouse = false;
  bool rotating = false;
  bool panning = false;

  // fly-to
  bool isFlying = false;
  double flyTime = 0.0, flyDuration = 0.0;
  double flyStartDistance = 0.0;
  glm::dvec3 flyStartFocus;
  glm::dquat flyStartOrient;

  // follow target
  std::shared_ptr<Planet> followTarget = nullptr;

  // internal helpers
  void applyDamped(double &value, double &velocity, double target, double dt, double tau = 0.12);
  glm::dquat anglesToQuat(double yaw, double pitch) const;
  void recomputePosition();
  double compressedDistanceToWorld(double d) const;
  double worldToCompressedDistance(double d) const;
};
