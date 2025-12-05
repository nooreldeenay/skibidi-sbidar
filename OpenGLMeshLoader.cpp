#include "GLTexture.h"
#include "Model_3DS.h"
#include "TextureBuilder.h"
#include <glew.h>
#include <glut.h>
#include <math.h>
#include <stdio.h>
#include <string>
#include <vector>

#define PI 3.14159265358979323846
#define DEG2RAD(x) ((x) * PI / 180.0)

int WIDTH = 1280;
int HEIGHT = 720;

GLuint tex;
char title[] = "Skibidi Zbidar - Basics";

// 3D Projection Options
GLdouble fovy = 45.0;
GLdouble aspectRatio = (GLdouble)WIDTH / (GLdouble)HEIGHT;
GLdouble zNear = 0.1;
GLdouble zFar = 1000;

class Vector {
public:
  GLdouble x, y, z;
  Vector() {}
  Vector(GLdouble _x, GLdouble _y, GLdouble _z) : x(_x), y(_y), z(_z) {}
  void operator+=(float value) {
    x += value;
    y += value;
    z += value;
  }
};

//=======================================================================
// Configuration Section
//=======================================================================

// Player Configuration
double playerX = 0;
double playerY = 0;
double playerZ = 0;
double playerRot = 0;
double playerRadius = 0.6;
double playerSpeed = 0.1;
double playerScale = 0.1;

// Enemy Configuration (Frog)
double enemySpeed = 0.05;
double frogRadius = 0.3;
double frogScale = 2.0;

// Collectible Configuration
double collectibleRadius = 0.5;

// Environment Configuration
double treeScale = 0.7;
double treeRadius = 1.0;

// Camera Configuration
double cameraYaw = 0.0;
double cameraPitch = 20.0;
double cameraDistance = 10.0;
double mouseSensitivity = 0.2; // Decreased from 0.3

// Damping Goals
double goalCameraYaw = 0.0;
double goalCameraPitch = 20.0;

// Game Logic Configuration
int score = 0;
bool isGameOver = false;
bool hasWon = false;
float timeOfDay = 0.0f;  // 0 to 360 degrees
float daySpeed = 0.066f; // 360 deg / 90 sec / 60 fps approx

// Firefly Configuration
double fireflyRadius = 1.0;
double fireflyHeight = 0.5;
double fireflySpeed = 2.0; // Degrees per frame
double fireflySize = 0.03;
double fireflyAngle = 0.0;
float firefly1Pos[4] = {0, 0, 0, 1.0}; // w=1 for positional
float firefly2Pos[4] = {0, 0, 0, 1.0};

// Input State
bool keyState[256];
bool mouseLocked = true;

// Camera State
bool isThirdPerson = true;
Vector Eye(0, 0, 0);
Vector At(0, 0, 0);
Vector Up(0, 1, 0);

int cameraZoom = 0;

// Model Variables
Model_3DS model_player;
Model_3DS model_tree;
Model_3DS model_frog;

// Textures
GLTexture tex_ground;

// Structs
struct Collectible {
  double x, y, z;
  bool active;
  bool isGolden;
};

struct Enemy {
  double x, y, z;
  double startX;
  double range;
  double speed;
  int direction; // 1 or -1
};

struct Obstacle {
  double x, y, z;
  double radius;
};

std::vector<Collectible> collectibles;
std::vector<Enemy> enemies;
std::vector<Obstacle> rocks;
std::vector<Obstacle> branches;

// Configuration for Obstacles
double rockRadius = 0.5;
double branchRadius = 0.3;
double recoilAmount = 1.0;
double recoilDuration = 1.0;      // Seconds
double recoilSlideDuration = 0.5; // Time spent actually moving
int numRocks = 10;
int numBranches = 10;

// Recoil State
bool isRecoiling = false;
float recoilTimer = 0.0f;
double recoilStartX = 0;
double recoilStartZ = 0;
double recoilTargetX = 0;
double recoilTargetZ = 0;

//=======================================================================
// Helper Functions
//=======================================================================
void print(int x, int y, std::string string) {
  glMatrixMode(GL_PROJECTION);
  glPushMatrix();
  glLoadIdentity();
  glOrtho(0, WIDTH, 0, HEIGHT, -1, 10);
  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
  glLoadIdentity();
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_LIGHTING);

  glRasterPos2i(x, y);
  void *font = GLUT_BITMAP_HELVETICA_18;
  for (unsigned int i = 0; i < string.length(); i++) {
    glutBitmapCharacter(font, string[i]);
  }

  glEnable(GL_LIGHTING);
  glEnable(GL_DEPTH_TEST);
  glMatrixMode(GL_PROJECTION);
  glPopMatrix();
  glMatrixMode(GL_MODELVIEW);
  glPopMatrix();
}

bool checkCollision(double x, double z) {
  // Boundaries
  if (x < -49 || x > 49 || z < -49 || z > 49)
    return false;

  // Tree
  float dx = x - 10;
  float dz = z - 0;
  if (sqrt(dx * dx + dz * dz) < treeRadius)
    return false;

  return true;
}

//=======================================================================
// Lighting Configuration Function
//=======================================================================
void InitLightSource() {
  glEnable(GL_LIGHTING);
  glEnable(GL_LIGHT0);

  // Initial setup, will be updated in loop
  GLfloat ambient[] = {0.1f, 0.1f, 0.1, 1.0f};
  glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
  GLfloat diffuse[] = {0.5f, 0.5f, 0.5f, 1.0f};
  glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
  GLfloat specular[] = {1.0f, 1.0f, 1.0f, 1.0f};
  glLightfv(GL_LIGHT0, GL_SPECULAR, specular);
  GLfloat light_position[] = {0.0f, 10.0f, 0.0f, 1.0f};
  glLightfv(GL_LIGHT0, GL_POSITION, light_position);

  // Firefly 1 (Green)
  glEnable(GL_LIGHT1);
  GLfloat ambient1[] = {0.0f, 0.2f, 0.0f, 1.0f};
  glLightfv(GL_LIGHT1, GL_AMBIENT, ambient1);
  GLfloat diffuse1[] = {0.0f, 0.8f, 0.0f, 1.0f};
  glLightfv(GL_LIGHT1, GL_DIFFUSE, diffuse1);
  GLfloat specular1[] = {0.0f, 1.0f, 0.0f, 1.0f};
  glLightfv(GL_LIGHT1, GL_SPECULAR, specular1);
  // Attenuation for local light
  glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 1.0f);
  glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 2.0f);
  glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 1.0f);

  // Firefly 2 (Green)
  glEnable(GL_LIGHT2);
  GLfloat ambient2[] = {0.0f, 0.2f, 0.0f, 1.0f};
  glLightfv(GL_LIGHT2, GL_AMBIENT, ambient2);
  GLfloat diffuse2[] = {0.0f, 0.8f, 0.0f, 1.0f};
  glLightfv(GL_LIGHT2, GL_DIFFUSE, diffuse2);
  GLfloat specular2[] = {0.0f, 1.0f, 0.0f, 1.0f};
  glLightfv(GL_LIGHT2, GL_SPECULAR, specular2);
  // Attenuation for local light
  glLightf(GL_LIGHT2, GL_CONSTANT_ATTENUATION, 1.0f);
  glLightf(GL_LIGHT2, GL_LINEAR_ATTENUATION, 2.0f);
  glLightf(GL_LIGHT2, GL_QUADRATIC_ATTENUATION, 1.0f);
}

//=======================================================================
// Material Configuration Function
//======================================================================
// void InitMaterial() {
//   glEnable(GL_COLOR_MATERIAL);
//   glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
//   GLfloat specular[] = {1.0f, 1.0f, 1.0f, 1.0f};
//   glMaterialfv(GL_FRONT, GL_SPECULAR, specular);
//   GLfloat shininess[] = {96.0f};
//   glMaterialfv(GL_FRONT, GL_SHININESS, shininess);
// }

//=======================================================================
// OpenGL Configuration Function
//=======================================================================
void myInit(void) {
  glClearColor(0.0, 0.0, 0.0, 0.0);
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  gluPerspective(fovy, aspectRatio, zNear, zFar);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  gluLookAt(Eye.x, Eye.y, Eye.z, At.x, At.y, At.z, Up.x, Up.y, Up.z);

  InitLightSource();
  // InitMaterial();
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_NORMALIZE);

  // Initialize key state
  for (int i = 0; i < 256; i++)
    keyState[i] = false;

  // Initialize Collectibles (Food)
  collectibles.push_back({10, 1, 10, true, false});
  collectibles.push_back({-10, 1, 10, true, false});
  collectibles.push_back({10, 1, -10, true, false});
  collectibles.push_back({-10, 1, -10, true, false});
  collectibles.push_back({0, 1, 15, true, false}); // Golden one

  // Initialize Enemies
  enemies.push_back({5, 0, 5, 5, 10, 0.1, 1});
  enemies.push_back({-5, 0, -5, -5, 10, 0.15, 1});

  // Initialize Rocks
  for (int i = 0; i < numRocks; i++) {
    double rx = (rand() % 100) - 50;
    double rz = (rand() % 100) - 50;
    rocks.push_back({rx, 0, rz, rockRadius});
  }

  // Initialize Branches
  for (int i = 0; i < numBranches; i++) {
    double bx = (rand() % 100) - 50;
    double bz = (rand() % 100) - 50;
    branches.push_back({bx, 0, bz, branchRadius});
  }
}

//=======================================================================
// Render Logic
//=======================================================================
void RenderGround() {
  // glDisable(GL_LIGHTING); // Removed to allow ground to be lit
  glColor3f(0.6, 0.6, 0.6);
  glEnable(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, tex_ground.texture[0]);
  glPushMatrix();
  glBegin(GL_QUADS);
  glNormal3f(0, 1, 0);
  glTexCoord2f(0, 0);
  glVertex3f(-50, 0, -50);
  glTexCoord2f(10, 0);
  glVertex3f(50, 0, -50);
  glTexCoord2f(10, 10);
  glVertex3f(50, 0, 50);
  glTexCoord2f(0, 10);
  glVertex3f(-50, 0, 50);
  glEnd();
  glPopMatrix();
  glEnable(GL_LIGHTING);
  glColor3f(1, 1, 1);
}

void updateCamera() {
  if (isThirdPerson) {
    // Damping
    cameraYaw += (goalCameraYaw - cameraYaw) * 0.1;
    cameraPitch += (goalCameraPitch - cameraPitch) * 0.1;
  } else {
    // No Damping in First Person (Instant)
    cameraYaw = goalCameraYaw;
    cameraPitch = goalCameraPitch;
  }

  if (isThirdPerson) {
    float radYaw = DEG2RAD(cameraYaw);
    float radPitch = DEG2RAD(cameraPitch);

    Eye.x = playerX + cameraDistance * sin(radYaw) * cos(radPitch);
    Eye.z = playerZ + cameraDistance * cos(radYaw) * cos(radPitch);
    Eye.y = playerY + cameraDistance * sin(radPitch);

    At.x = playerX;
    At.y = playerY;
    At.z = playerZ;
  } else {
    float radYaw = DEG2RAD(cameraYaw + 180);
    float radPitch = DEG2RAD(cameraPitch);

    Eye.x = playerX;
    Eye.y = playerY + 2.0;
    Eye.z = playerZ;

    At.x = Eye.x + 10.0 * sin(radYaw) * cos(radPitch);
    At.z = Eye.z + 10.0 * cos(radYaw) * cos(radPitch);
    At.y = Eye.y + 10.0 * sin(radPitch);
  }
  glLoadIdentity();
  gluLookAt(Eye.x, Eye.y, Eye.z, At.x, At.y, At.z, Up.x, Up.y, Up.z);
}
void movePlayer() {
  if (isGameOver || hasWon)
    return;

  if (isRecoiling) {
    recoilTimer += 0.016f; // Approx 60 FPS

    if (recoilTimer < recoilSlideDuration) {
      // Sliding Phase
      float t = recoilTimer / recoilSlideDuration;
      // Ease-out quadratic: 1 - (1-t)^2
      float easeT = 1.0f - (1.0f - t) * (1.0f - t);
      playerX = recoilStartX + (recoilTargetX - recoilStartX) * easeT;
      playerZ = recoilStartZ + (recoilTargetZ - recoilStartZ) * easeT;
    } else if (recoilTimer < recoilDuration) {
      // Pause Phase (Input blocked, no movement)
      playerX = recoilTargetX;
      playerZ = recoilTargetZ;
    } else {
      // End Recoil
      isRecoiling = false;
      playerX = recoilTargetX;
      playerZ = recoilTargetZ;
    }
    return; // Block input
  }

  // Movement vectors
  float moveX = 0;
  float moveZ = 0;
  bool moving = false;

  // Calculate Forward/Right vectors relative to Camera Yaw by decomposing
  // Look vector
  float camYawRad = DEG2RAD(cameraYaw);
  float forwardX = -sin(camYawRad);
  float forwardZ = -cos(camYawRad);
  float rightX = -forwardZ;
  float rightZ = forwardX;

  // Add movement components
  if (keyState['w'] || keyState['W']) {
    moveX += forwardX;
    moveZ += forwardZ;
    moving = true;
  }
  if (keyState['s'] || keyState['S']) {
    moveX -= forwardX;
    moveZ -= forwardZ;
    moving = true;
  }
  if (keyState['a'] || keyState['A']) {
    moveX -= rightX;
    moveZ -= rightZ;
    moving = true;
  }
  if (keyState['d'] || keyState['D']) {
    moveX += rightX;
    moveZ += rightZ;
    moving = true;
  }

  if (moving) {
    // Normalize to ensure consistent speed in all directions
    float len = sqrt(moveX * moveX + moveZ * moveZ);
    if (len > 0) {
      moveX /= len;
      moveZ /= len;
    }

    double nextX = playerX + moveX * playerSpeed;
    double nextZ = playerZ + moveZ * playerSpeed;

    // Obstacle Collision Check with Recoil
    bool hitObstacle = false;
    // Check Rocks
    for (const auto &r : rocks) {
      float dx = nextX - r.x;
      float dz = nextZ - r.z;
      if (sqrt(dx * dx + dz * dz) < r.radius + playerRadius) {
        hitObstacle = true;
        break;
      }
    }
    // Check Branches
    if (!hitObstacle) {
      for (const auto &b : branches) {
        float dx = nextX - b.x;
        float dz = nextZ - b.z;
        if (sqrt(dx * dx + dz * dz) < b.radius + playerRadius) {
          hitObstacle = true;
          break;
        }
      }
    }

    if (hitObstacle) {
      // Trigger Recoil Animation
      isRecoiling = true;
      recoilTimer = 0.0f;
      recoilStartX = playerX;
      recoilStartZ = playerZ;
      recoilTargetX = playerX - moveX * recoilAmount;
      recoilTargetZ = playerZ - moveZ * recoilAmount;
    } else {
      // Normal Collision Check
      if (checkCollision(nextX, nextZ)) {
        playerX = nextX;
        playerZ = nextZ;
      } else {
        // Sliding simple logic
        if (checkCollision(nextX, playerZ))
          playerX = nextX;
        else if (checkCollision(playerX, nextZ))
          playerZ = nextZ;
      }
    }

    // Rotation: Face movement direction standard
    playerRot = atan2(moveX, moveZ) * 180.0 / PI;
  }
}

void updateGameLogic() {
  if (isGameOver || hasWon)
    return;

  // Day/Night Cycle
  timeOfDay += daySpeed;
  if (timeOfDay > 360)
    timeOfDay -= 360;

  GLfloat lightIntensity[] = {0.7f, 0.7f, 0.7f, 1.0f};
  float brightness = 0.2f + 0.8f * sin(DEG2RAD(timeOfDay));
  if (brightness < 0.1f)
    brightness = 0.1f;
  lightIntensity[0] = brightness;
  lightIntensity[1] = brightness * 0.9f;
  lightIntensity[2] = brightness * 0.8f;

  GLfloat lightPosition[] = {0.0f, (GLfloat)(100.0f * sin(DEG2RAD(timeOfDay))),
                             (GLfloat)(100.0f * cos(DEG2RAD(timeOfDay))), 0.0f};

  glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);
  glLightfv(GL_LIGHT0, GL_AMBIENT, lightIntensity);
  glLightfv(GL_LIGHT0, GL_DIFFUSE, lightIntensity);

  // Update Fireflies
  fireflyAngle += fireflySpeed;
  if (fireflyAngle > 360)
    fireflyAngle -= 360;

  float fAngleRad1 = fireflyAngle * PI / 180.0;
  float fAngleRad2 = (fireflyAngle + 180) * PI / 180.0;

  firefly1Pos[0] = playerX + fireflyRadius * cos(fAngleRad1);
  firefly1Pos[1] = playerY + fireflyHeight;
  firefly1Pos[2] = playerZ + fireflyRadius * sin(fAngleRad1);

  firefly2Pos[0] = playerX + fireflyRadius * cos(fAngleRad2);
  firefly2Pos[1] = playerY + fireflyHeight;
  firefly2Pos[2] = playerZ + fireflyRadius * sin(fAngleRad2);

  glLightfv(GL_LIGHT1, GL_POSITION, firefly1Pos);
  glLightfv(GL_LIGHT2, GL_POSITION, firefly2Pos);

  // Collectibles
  bool allCollected = true;
  for (auto &c : collectibles) {
    if (c.active) {
      allCollected = false;
      float dx = playerX - c.x;
      float dz = playerZ - c.z;
      // Collectible radius + Player Radius
      if (sqrt(dx * dx + dz * dz) < collectibleRadius + playerRadius) {
        c.active = false;
        score += 10;
      }
    }
  }
  if (allCollected)
    hasWon = true;

  // Enemies
  for (auto &e : enemies) {
    // Enemy Speed Global
    e.x += enemySpeed * e.direction;
    if (abs(e.x - e.startX) > e.range) {
      e.direction *= -1;
    }

    float dx = playerX - e.x;
    float dz = playerZ - e.z;
    // Enemy Radius + Player Radius
    if (sqrt(dx * dx + dz * dz) < frogRadius + playerRadius) {
      isGameOver = true;
    }
  }
}

void renderHUD() {
  glColor3f(1, 1, 1);
  std::string scoreStr = "Score: " + std::to_string(score);
  print(10, HEIGHT - 30, scoreStr);
  print(10, HEIGHT - 55, "Mouse locked. Press ALT to unlock.");

  if (isGameOver) {
    print(WIDTH / 2 - 50, HEIGHT / 2, "GAME OVER");
  }
  if (hasWon) {
    print(WIDTH / 2 - 50, HEIGHT / 2, "YOU WIN!");
  }
}

//=======================================================================
// Display Function
//=======================================================================
void myDisplay(void) {
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  movePlayer();
  updateGameLogic();
  updateCamera();

  RenderGround();

  // Draw Tree Model
  glPushMatrix();
  glTranslatef(10, 0, 0);
  glScalef(treeScale, treeScale, treeScale);
  model_tree.Draw();
  glPopMatrix();

  // Draw Player
  if (!isGameOver) {
    glPushMatrix();
    glTranslatef(playerX, playerY, playerZ);
    glRotatef(playerRot, 0, 1, 0);
    glRotatef(90.f, 1, 0, 0);
    glScalef(playerScale, playerScale, playerScale);
    model_player.Draw();
    glPopMatrix();
  }

  // Draw Collectibles
  for (const auto &c : collectibles) {
    if (c.active) {
      glPushMatrix();
      glTranslatef(c.x, c.y, c.z);
      if (c.isGolden)
        glColor3f(1, 0.84, 0);
      else
        glColor3f(1, 0, 0);
      glutSolidSphere(collectibleRadius, 10, 10);
      glColor3f(1, 1, 1);
      glPopMatrix();
    }
  }

  // Draw Enemies (Frogs)
  for (const auto &e : enemies) {
    glPushMatrix();
    glTranslatef(e.x, e.y, e.z);

    // Frog Rotation Correction
    // If "looking up", they probably have an extra 90 deg rotation on X or Z.
    // Usually 3DS models need -90 on X to stand up.
    // If it was looking up before, try adjusting this.

    // Face direction
    // Face direction
    if (e.direction > 0)
      glRotatef(90, 0, 1, 0);
    else
      glRotatef(-90, 0, 1, 0);

    glScalef(frogScale, frogScale,
             frogScale); // Increased scale for visibility
    model_frog.Draw();
    glPopMatrix();
  }

  // Skybox
  glPushMatrix();
  GLUquadricObj *qobj;
  qobj = gluNewQuadric();
  glTranslated(50, 0,
               0); // This translation seems odd for a skybox, usually it's
                   // centered on 0 or camera, but keeping as is per user code
  glRotated(90, 1, 0, 1);
  glBindTexture(GL_TEXTURE_2D, tex);
  gluQuadricTexture(qobj, true);
  gluQuadricNormals(qobj, GL_SMOOTH);
  gluSphere(qobj, 100, 100, 100);
  gluDeleteQuadric(qobj);
  glPopMatrix();

  // Draw Sun
  glPushMatrix();
  glDisable(GL_LIGHTING);
  GLfloat sunPos[] = {0.0f, 90.0f * sin(DEG2RAD(timeOfDay)),
                      90.0f * cos(DEG2RAD(timeOfDay))};
  glTranslatef(sunPos[0], sunPos[1], sunPos[2]);
  glColor3f(1.0, 1.0, 0.8); // Yellowish
  glutSolidSphere(3.0, 20, 20);
  glEnable(GL_LIGHTING);
  glPopMatrix();

  // Draw Fireflies
  glPushMatrix();
  glDisable(GL_LIGHTING);
  glColor3f(0.2f, 1.0f, 0.2f); // Neon Green

  // Firefly 1
  glPushMatrix();
  glTranslatef(firefly1Pos[0], firefly1Pos[1], firefly1Pos[2]);
  glutSolidSphere(fireflySize, 10, 10);
  glPopMatrix();

  // Firefly 2
  glPushMatrix();
  glTranslatef(firefly2Pos[0], firefly2Pos[1], firefly2Pos[2]);
  glutSolidSphere(fireflySize, 10, 10);
  glPopMatrix();

  // Draw Rocks
  for (const auto &r : rocks) {
    glPushMatrix();
    glTranslatef(r.x, r.y, r.z);
    glColor3f(0.5, 0.5, 0.5); // Grey
    glutSolidSphere(r.radius, 10, 10);
    glPopMatrix();
  }

  // Draw Branches
  for (const auto &b : branches) {
    glPushMatrix();
    glTranslatef(b.x, b.y, b.z);
    glColor3f(0.55, 0.27, 0.07); // Brown
    glRotatef(90, 1, 0, 0);      // Lay flat roughly
    glutSolidCone(b.radius, 1.0, 10, 10);
    glPopMatrix();
  }

  glColor3f(1, 1, 1);
  glEnable(GL_LIGHTING);
  glPopMatrix();

  renderHUD();

  glutSwapBuffers();
}

//=======================================================================
// Keyboard Function
//=======================================================================
void myKeyboard(unsigned char button, int x, int y) {
  keyState[button] = true;

  if (button == 'c' || button == 'C') {
    isThirdPerson = !isThirdPerson;
    goalCameraPitch = 0;
    goalCameraYaw = 0;
  }
  if (button == 27) {
    exit(0);
  }
}

void myKeyboardUp(unsigned char button, int x, int y) {
  keyState[button] = false;
}

//=======================================================================
// Motion Function
//=======================================================================
void myMotion(int x, int y) {
  y = HEIGHT - y;
  if (cameraZoom - y > 0) {
  } else {
  }
  cameraZoom = y;
}

//=======================================================================
// Mouse Function
//=======================================================================
//=======================================================================
// Mouse Functions
//=======================================================================
void myPassiveMotion(int x, int y) {
  if (!mouseLocked)
    return;

  int centerX = WIDTH / 2;
  int centerY = HEIGHT / 2;

  int dx = x - centerX;
  int dy = y - centerY;

  if (dx == 0 && dy == 0)
    return;

  goalCameraYaw -= dx * mouseSensitivity;
  goalCameraPitch += dy * mouseSensitivity;

  if (goalCameraPitch > 89.0f)
    goalCameraPitch = 89.0f;
  if (goalCameraPitch < -89.0f)
    goalCameraPitch = -89.0f;

  glutWarpPointer(centerX, centerY);
}

void myMouse(int button, int state, int x, int y) {
  y = HEIGHT - y;
  if (state == GLUT_DOWN)
    cameraZoom = y;
}

//=======================================================================
// Reshape Function
//=======================================================================
void myReshape(int w, int h) {
  if (h == 0)
    h = 1;
  WIDTH = w;
  HEIGHT = h;
  glViewport(0, 0, w, h);
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  gluPerspective(fovy, (GLdouble)WIDTH / (GLdouble)HEIGHT, zNear, zFar);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  gluLookAt(Eye.x, Eye.y, Eye.z, At.x, At.y, At.z, Up.x, Up.y, Up.z);
}

//=======================================================================
// Assets Loading Function
//=======================================================================
void LoadAssets() {
  model_player.Load("Models/house/house.3DS");
  model_tree.Load("Models/tree/Tree1.3ds");
  tex_ground.Load("Textures/ground.bmp");
  model_frog.Load("Models/frog/frog.3ds");
  loadBMP(&tex, "Textures/blu-sky-3.bmp", true);
}

//=======================================================================
// Timer Function
//=======================================================================
void myTimer(int value) {
  glutPostRedisplay();
  glutTimerFunc(16, myTimer, 0);
}

//=======================================================================
// Main Function
//=======================================================================
int main(int argc, char **argv) {
  glutInit(&argc, argv);
  glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
  glutInitWindowSize(WIDTH, HEIGHT);
  glutInitWindowPosition(100, 150);
  glutCreateWindow(title);

  glutDisplayFunc(myDisplay);
  glutKeyboardFunc(myKeyboard);
  glutKeyboardUpFunc(myKeyboardUp);
  glutPassiveMotionFunc(myPassiveMotion);
  glutMotionFunc(myMotion);
  glutMouseFunc(myMouse);
  glutReshapeFunc(myReshape);

  glutSetCursor(GLUT_CURSOR_NONE);
  glutWarpPointer(WIDTH / 2, HEIGHT / 2);
  glutReshapeFunc(myReshape);

  glutTimerFunc(0, myTimer, 0);

  myInit();
  LoadAssets();
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_LIGHTING);
  glEnable(GL_LIGHT0); // Sun
  glEnable(GL_LIGHT1); // Firefly 1
  glEnable(GL_LIGHT2); // Firefly 2
  glEnable(GL_NORMALIZE);
  glEnable(GL_COLOR_MATERIAL);
  glShadeModel(GL_SMOOTH);

  glutMainLoop();
}
