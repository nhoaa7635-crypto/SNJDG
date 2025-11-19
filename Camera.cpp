#define GLM_ENABLE_EXPERIMENTAL
#include "Camera.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <GLFW/glfw3.h>
#include "../entities/Planet.hpp"

Camera::Camera(int width, int height)
: width_(width), height_(height) {
  targetOrientation = orientation;
  targetFocusPos = focusPos;
  targetDistance = distance;
}

void Camera::setMode(Mode m) {
  mode_ = m;
}

void Camera::setFocus(const glm::dvec3 &wp, double radius) {
  targetFocusPos = wp;
  // optionally set a default distance relative to target radius
  if (!isFlying) {
    targetDistance = std::clamp(radius * 4.0, minDistance, maxDistance);
  }
  isFlying = false;
}

void Camera::flyTo(const glm::dvec3 &worldPos, double tgtDist, double durationSec) {
  flyStartFocus = targetFocusPos;
  flyStartDistance = targetDistance;
  flyStartOrient = targetOrientation;

  targetFocusPos = worldPos;
  targetDistance = std::clamp(tgtDist, minDistance, maxDistance);

  isFlying = true;
  flyTime = 0.0;
  flyDuration = std::max(0.01, durationSec);
}

void Camera::onMouseMove(double x, double y) {
  if (!hasLastMouse) { lastMouseX = x; lastMouseY = y; hasLastMouse = true; return; }
  double dx = x - lastMouseX;
  double dy = y - lastMouseY;
  lastMouseX = x;
  lastMouseY = y;

  if (rotating) {
    // rotate around focus: use yaw (y axis) and pitch (camera local right)
    double yaw = -dx * mouseRotateSpeed * 0.002;
    double pitch = -dy * mouseRotateSpeed * 0.002;
    glm::dquat qYaw = glm::angleAxis(yaw, glm::dvec3(0.0, 1.0, 0.0));
    glm::dvec3 right = glm::normalize(glm::cross(glm::dvec3(0.0,1.0,0.0), glm::dvec3(0.0,0.0,-1.0)));
    glm::dquat qPitch = glm::angleAxis(pitch, glm::dvec3(1.0, 0.0, 0.0));
    // apply in camera-local coords: rotate orientation
    targetOrientation = glm::normalize(qYaw * targetOrientation * qPitch);
  }
  if (panning) {
    // pan in screen plane: convert mouse delta to world offsets proportional to distance
    double panScale = mousePanSpeed * (targetDistance * 0.001);
    // compute right and up from targetOrientation
    glm::dvec3 forward = glm::rotate(targetOrientation, glm::dvec3(0.0,0.0,-1.0));
    glm::dvec3 up = glm::rotate(targetOrientation, glm::dvec3(0.0,1.0,0.0));
    glm::dvec3 right = glm::cross(forward, up);
    targetFocusPos += -right * (dx * panScale) + up * (dy * panScale);
  }
}

void Camera::onMouseScroll(double yoffset) {
  // exponential zooming: one scroll step multiplies distance by zoomExp^(-yoffset)
  if (yoffset == 0.0) return;
  // adjust targetDistance multiplicatively
  double mul = std::pow(zoomExp, -yoffset);
  targetDistance = std::clamp(targetDistance * mul, minDistance, maxDistance);
}

void Camera::onMouseButton(int button, int action) {
  // assume we map: left button rotate, middle button pan, right button maybe rotate free
  if (button == GLFW_MOUSE_BUTTON_LEFT) {
    rotating = (action == GLFW_PRESS);
  } else if (button == GLFW_MOUSE_BUTTON_MIDDLE) {
    panning = (action == GLFW_PRESS);
  }
}

void Camera::onKey(int key, int action) {
  // simple WASD QE movement relative to camera forward/right
  if (action != GLFW_PRESS && action != GLFW_REPEAT) return;
  glm::dvec3 forward = glm::rotate(targetOrientation, glm::dvec3(0.0,0.0,-1.0));
  glm::dvec3 up = glm::rotate(targetOrientation, glm::dvec3(0.0,1.0,0.0));
  glm::dvec3 right = glm::normalize(glm::cross(forward, up));
  double speed = keyboardMoveSpeed * (targetDistance * 0.001);
  if (key == GLFW_KEY_W) targetFocusPos += forward * speed;
  if (key == GLFW_KEY_S) targetFocusPos -= forward * speed;
  if (key == GLFW_KEY_A) targetFocusPos -= right * speed;
  if (key == GLFW_KEY_D) targetFocusPos += right * speed;
  if (key == GLFW_KEY_Q) targetFocusPos -= up * speed;
  if (key == GLFW_KEY_E) targetFocusPos += up * speed;
}

void Camera::applyDamped(double &value, double &velocity, double target, double dt, double tau) {
  // critically damped spring (approx), tau is time constant
  if (dt <= 0.0) { value = target; velocity = 0.0; return; }
  double k = 1.0 / (tau * tau);
  double c = 2.0 / tau;
  // semi-implicit Euler integration
  double a = k * (target - value) - c * velocity;
  velocity += a * dt;
  value += velocity * dt;
}

void Camera::update(double dt) {
  // 0) 如果正在跟随目标，更新焦点位置
  if (followTarget && !isFlying) {
    // 这里我们假设行星位置会在Application中通过setFocus更新
    // 跟随模式主要是在飞行结束后保持锁定状态
  }

  // 1) fly-to overrides smoothing: easing cubic
  if (isFlying) {
    flyTime += dt;
    double t = std::min(1.0, flyTime / flyDuration);
    // smoothstep (cubic)
    double s = t * t * (3.0 - 2.0 * t);
    targetOrientation = glm::slerp(flyStartOrient, targetOrientation, s);
    targetFocusPos = glm::mix(flyStartFocus, targetFocusPos, s);
    targetDistance = flyStartDistance * (1.0 - s) + targetDistance * s;
    if (t >= 1.0) {
      isFlying = false;
      // 飞行结束后，如果设置了跟随目标，进入跟随模式
      if (followTarget) {
        std::cout << "[Camera] Flight complete, now following: " << followTarget->getName() << std::endl;
      }
    }
  }

  // 2) smoothing for distance and focus
  applyDamped(distance, distanceVelocity, targetDistance, dt, 0.08);
  // focus is vector: apply critically damped per-component
  for (int i=0;i<3;i++) {
    // simple per-component damping
    double v = ((double*)&focusVelocity)[i];
    double target = ((double*)&targetFocusPos)[i];
    double &val = ((double*)&focusPos)[i];
    applyDamped(val, v, target, dt, 0.1);
    ((double*)&focusVelocity)[i] = v;
  }
  // orientation: slerp toward targetOrientation
  orientation = glm::slerp(orientation, targetOrientation, std::clamp(dt * 10.0, 0.0, 1.0));

  // recompute camera world position from orientation + focus + distance
  recomputePosition();
}

void Camera::recomputePosition() {
  // camera looks along -Z in local space
  glm::dvec3 forward = glm::rotate(orientation, glm::dvec3(0.0,0.0,-1.0));
  pos = focusPos - forward * distance;
}

glm::dmat4 Camera::viewMatrix() const {
  // lookAt from pos to focusPos
  return glm::lookAt(glm::dvec3(pos), glm::dvec3(focusPos), glm::dvec3(0.0,1.0,0.0));
}

glm::dmat4 Camera::projMatrix() const {
  double fov = glm::radians(45.0);
  double aspect = double(width_) / double(height_);
  double nearz = std::max(1e-6, distance * 1e-6);
  double farz = distance * 10.0 + 1e6;
  return glm::perspective(fov, aspect, nearz, farz);
}

glm::dvec3 Camera::worldRayFromScreen(double sx, double sy) const {
  // sx, sy in [0,width), [0,height)
  double nx = (2.0 * sx / width_) - 1.0;
  double ny = 1.0 - (2.0 * sy / height_);
  glm::dvec4 clip = glm::dvec4(nx, ny, -1.0, 1.0);
  glm::dmat4 invPV = glm::inverse(projMatrix() * viewMatrix());
  glm::dvec4 worldNear = invPV * clip;
  worldNear /= worldNear.w;
  glm::dvec3 dir = glm::normalize(glm::dvec3(worldNear) - pos);
  return dir;
}

glm::dvec3 Camera::getPosition() const { return pos; }
glm::dvec3 Camera::getForward() const { return glm::normalize(glm::dvec3(glm::rotate(orientation, glm::dvec3(0.0,0.0,-1.0)))); }

glm::dquat Camera::anglesToQuat(double yaw, double pitch) const {
  glm::dquat qYaw = glm::angleAxis(yaw, glm::dvec3(0.0, 1.0, 0.0));
  glm::dquat qPitch = glm::angleAxis(pitch, glm::dvec3(1.0, 0.0, 0.0));
  return glm::normalize(qYaw * qPitch);
}

double Camera::compressedDistanceToWorld(double d) const {
  // 压缩距离到真实世界的映射
  // 使用简单的指数映射
  return d * 100.0; // 简化实现，实际应根据需要调整
}

double Camera::worldToCompressedDistance(double d) const {
  // 真实世界距离到压缩距离的映射
  return d / 100.0; // 简化实现，实际应根据需要调整
}

// 实现跟随功能的方法
void Camera::setFollowTarget(std::shared_ptr<Planet> planet) {
    followTarget = planet;
    if (planet) {
        // 立即设置焦点到行星当前位置
        targetFocusPos = glm::dvec3(0.0); // 初始位置，实际位置会在update中更新
        std::cout << "[Camera] Now following: " << planet->getName() << std::endl;
    }
}

void Camera::clearFollowTarget() {
    if (followTarget) {
        std::cout << "[Camera] Stopped following: " << followTarget->getName() << std::endl;
    }
    followTarget = nullptr;
}

std::string Camera::getFollowTargetName() const {
    if (followTarget) {
        return followTarget->getName();
    }
    return "";
}
