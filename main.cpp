/*
 *  WITHIN REACH
 *  "Care Within Reach. Love Beyond Distance."
 *
 *  Keys
 *    SPACE   full demo (oxygen, medication, message)
 *    O       oxygen on / off
 *    M       medication delivery
 *    W       write message
 *    P       open / close the writing panel
 *    1 2 3   front / side / top view, 4 perspective, 5 exploded view
 *    Arrows  rotate camera
 *    + / -   zoom
 *    R       reset, ESC quit
 *
 *  References
 *   [1] S. Barrett, stb_image.h (image loader). https://github.com/nothings/stb
 *   [2] S. Kishore, Make Me a Hanzi (stroke data for the handwriting, Arphic Public License).
 *       https://github.com/skishore/makemeahanzi
 *   [3] GameDev.net, "A Practical Guide to Bezier Curves".
 *       https://www.gamedev.net/articles/programming/math-and-physics/practical-guide-to-bezier-curves-r3166/
 *   [4] Lighthouse3D, GLUT Tutorial, "Stroke Fonts".
 *       https://www.lighthouse3d.com/tutorials/glut-tutorial/stroke-fonts
 *   [5] ambientCG, "WoodFloor051" floor texture (CC0 1.0). https://ambientcg.com/a/WoodFloor051
 *   [6] LearnOpenGL, "Blending". https://learnopengl.com/Advanced-OpenGL/Blending
 *   [7] WenQuanYi Zen Hei font, used to make the Chinese text images. https://sourceforge.net/projects/wqy/
 *   [8] M. J. Kilgard, "Improving Shadows and Reflections via the Stencil Buffer", NVIDIA.
 *       https://cgvr.informatik.uni-bremen.de/teaching/cg_literatur/Stencil%20Buffer%20Tutorial.pdf
 *   [9] Khronos OpenGL Reference Pages: glStencilFunc, glStencilOp.
 *       https://registry.khronos.org/OpenGL-Refpages/gl4/html/glStencilFunc.xhtml
 *       https://registry.khronos.org/OpenGL-Refpages/gl4/html/glStencilOp.xhtml
 */

#include <windows.h>
#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"	// [1]

#include "handwriting_data.h"	// [2] stroke points of "xiang ni le"

// ===== 1. Geometry parameters (cm) =====
const float PI = 3.14159265f;

// main housing
const float BODY_HALF_W = 21.0f;	// X: -21 .. 21
const float BODY_HALF_D = 22.5f;	// Z: -22.5 .. 22.5
const float BODY_R = 4.0f;	// radius of the rounded vertical edges
const float OXYGEN_TOP = 40.0f;	// oxygen module Y: 0 .. 40
const float BODY_TOP = 58.0f;	// medication chamber Y: 40 .. 58
const float WIN_X0 = -17.0f, WIN_X1 = 9.0f;	// clear window on the chamber front

// medication turntable
const float TT_CX = 2.0f, TT_CZ = 2.0f;	// centre in plan
const float TT_R = 13.0f;
const float TT_Y = 50.5f;	// top of the base disk
const float TT_WALL = 3.5f;	// height of the partition walls
const float TT_POCKET_R = 8.5f;	// distance of a pill pocket from the centre

// dispensing door and chute
const float DOOR_X = 14.0f, DOOR_Y = 51.6f;	// door centre on the front face
const float CHUTE_IN[3] = { 14.0f, 51.3f, 23.0f };
const float CHUTE_OUT[3] = { 24.5f, 50.3f, 33.0f };	// outlet
const float CHUTE_R = 1.0f;
const float SPOUT_LEN = 7.5f;	// spout reaches x = 32, right above the medication cup

// writing panel
const float PANEL_W = 30.0f, PANEL_LEN = 25.0f, PANEL_THICK = 1.5f;
const float PANEL_HINGE_Z = 19.0f;	// hinge near the FRONT edge, rear edge lifts
const float PANEL_OPEN_DEG = 65.0f;
const float PANEL_CZ = PANEL_HINGE_Z - PANEL_LEN / 2;	// panel centre (z) when stowed
const float PANEL_SLIDE = 30.0f;	// slide-out distance towards the bed (-X)
const float PANEL_RAISE = 2.0f;	// rises a little when out, to clear the blanket

// telescopic column
const float PIVOT_X = 31.0f, PIVOT_Z = -29.0f;
const float R_SLEEVE = 4.5f, R_STAGE1 = 3.3f, R_STAGE2 = 2.3f;
const float SLEEVE_Y0 = 2.0f, SLEEVE_LEN = 28.0f;	// Y: 2 .. 30
const float STAGE1_Y0 = 6.0f, STAGE1_LEN = 26.0f;	// collapsed Y: 6 .. 32
const float STAGE2_OFF = 4.0f, STAGE2_LEN = 24.0f;	// collapsed Y: 10 .. 34
const float STAGE1_TRAVEL = 20.0f, STAGE2_TRAVEL = 18.0f;
const float LIFT_MAX = STAGE1_TRAVEL + STAGE2_TRAVEL;	// 38 cm

// column mount
const float PLINTH_H = 3.0f;
const float PLINTH_X0 = -23.0f, PLINTH_X1 = 38.0f;
const float PLINTH_Z0 = -36.0f, PLINTH_Z1 = 24.5f;
const float SPINE_TOP = 30.0f;

// swing arm and tray
const float ARM_W = 4.0f, ARM_THICK = 3.0f, HUB_R = 4.0f, POST_H = 3.0f;
const float TRAY_W = 35.0f, TRAY_D = 25.0f, TRAY_THICK = 2.0f;
const float CUP_DX = -12.0f, CUP_DZ = -4.0f;	// medication cup on the tray
const float CUP_R = 3.8f, CUP_H = 7.0f;

// tray centre positions (design brief)
const float DOCK_X = 44.0f, DOCK_Z = 37.0f;
const float DELIVER_X = -30.0f, DELIVER_Z = -0.65f;

// room
const float BED_EDGE_X = -24.0f, BED_W = 90.0f;
const float BED_Z0 = -70.0f, BED_Z1 = 130.0f;
const float MATTRESS_TOP = 55.0f;
const float WALL_Z = -80.0f, WALL_X = -170.0f;

// set in init()
float ARM_LEN, DOCK_DEG, DELIVER_DEG, DOOR_ANG;

// ===== 2. State =====
// Mechanism
float gLift = 0.0f;
float gArmDeg = 0.0f;	// swing angle about Y
float gTurnDeg = 0.0f;
float gDoorDeg = 0.0f;	// dispensing door, 0 = closed
float gPanelDeg = 0.0f;	// writing panel, 0 = closed
float gPanelTarget = 0.0f;
float gPanelOut = 0.0f;	// 0 stowed on the housing .. 1 swung out to the bedside
bool gPillInCup = false;
bool gPillMoving = false;
float gPillPos[3];

// Communication
float gScreenOn = 0.0f;	// 0 dark .. 1 lit
float gWriteLen = 0.0f;	// length of handwriting drawn so far
float gInkAlpha = 1.0f;
float gCleanAlpha = 0.0f;
float gReplyAlpha = 0.0f;	// reply on the panel
float gPhoneSlide = 0.0f;	// 0 hidden .. 1 shown
int gPhoneStage = 0;	// 0 empty, 1 message, 2 reply
float gParticleT = -1.0f;	// <0 = no particle
bool gParticleBack = false;
float gSloganAlpha = 0.0f;

// Pulse oximeter on the tray (simulated)
float gOxiOpen = 0.0f;	// 0 closed .. 1 clip open
int gOxiShow = 0;	// display: 0 off, 1 measuring, 2 reading shown
float gSyncT = -1.0f;	// <0 none, 0..1 health data particle to the family phone
bool gPhoneHealth = false;	// the family phone has received today's health update

// Oxygen concentrator (simulated)
bool gO2 = false;
float gO2Level = 0.0f;	// 0 .. 1, smooth power-up of the lights and flow

// Presentation
float gExplode = 0.0f, gExplodeTarget = 0.0f;
int gView = 4;
float gYaw = 30.0f, gPitch = 24.0f, gDist = 210.0f;
float gOrthoHalf = 85.0f, gPanX = 0.0f, gPanY = 0.0f;
int gWinW = 1280, gWinH = 760;
float gTime = 0.0f;
int gLastMs = 0;
char gMessage[96] = "";
int gDemo = 0;	// SPACE demo step: 1 oxygen, 2 medication, 3 message
float gDemoT = 0.0f;	// time spent in the oxygen intro

// Resources
GLuint gTexWood = 0, gTexMsg = 0, gTexReply = 0;
float gMsgAspect = 3.2f, gReplyAspect = 6.4f;
bool gShadowPass = false;	// true while drawing flat shadows

// ===== 3. Helpers =====
void setColor(float r, float g, float b)
{
    if (gShadowPass) return;	// shadows keep one flat colour
    glColor3f(r, g, b);	// GL_COLOR_MATERIAL turns this into the material colour
}

void setShine(float s, float shininess)
{
    if (gShadowPass) return;
    GLfloat m[] = { s, s, s, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, m);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);
}

float clamp01(float x)
{
    if (x < 0) return 0;
    if (x > 1) return 1;
    return x;
}
float smoothStep(float p) { p = clamp01(p); return p * p * (3.0f - 2.0f * p); }
float lerp(float a, float b, float t) { return a + (b - a) * t; }

// open tube along +Z (GL_QUAD_STRIP, like draw_cylinder in Example 3DLogo)
void drawTube(float r0, float r1, float h, int n)
{
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= n; i++) {
        float a = 2 * PI * i / n, c = cosf(a), s = sinf(a);
        glNormal3f(c, s, 0);
        glVertex3f(r0 * c, r0 * s, 0);
        glVertex3f(r1 * c, r1 * s, h);
    }
    glEnd();
}

// flat disk facing +Z
void drawDiskZ(float r, int n)
{
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0, 0, 1);
    glVertex3f(0, 0, 0);
    for (int i = 0; i <= n; i++) {
        float a = 2 * PI * i / n;
        glVertex3f(r * cosf(a), r * sinf(a), 0);
    }
    glEnd();
}

void drawBox(float x0, float y0, float z0, float x1, float y1, float z1)
{
    glPushMatrix();
    glTranslatef((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2);
    glScalef(x1 - x0, y1 - y0, z1 - z0);
    glutSolidCube(1.0);
    glPopMatrix();
}

// cylinder along +Y
void drawCylinderY(float r, float y0, float y1)
{
    glPushMatrix();
    glTranslatef(0, y0, 0);
    glRotatef(-90, 1, 0, 0);	// drawTube points along +Z
    drawTube(r, r, y1 - y0, 32);
    glPushMatrix();
    glRotatef(180, 1, 0, 0);	// bottom cap
    drawDiskZ(r, 32);
    glPopMatrix();
    glTranslatef(0, 0, y1 - y0);	// top cap
    drawDiskZ(r, 32);
    glPopMatrix();
}

// Cylinder from point a to point b
void drawCylinderBetween(const float a[3], const float b[3], float r)
{
    float dx = b[0] - a[0], dy = b[1] - a[1], dz = b[2] - a[2];
    float len = sqrtf(dx * dx + dy * dy + dz * dz);
    float angle = acosf(dz / len) * 180.0f / PI;	// rotate +Z onto (dx,dy,dz)
    glPushMatrix();
    glTranslatef(a[0], a[1], a[2]);
    glRotatef(angle, -dy, dx, 0);
    drawTube(r, r, len, 24);
    glPopMatrix();
}

// rounded rectangle outline in the X-Z plane
const int MAX_OUTLINE = 128;
struct Outline { int n; float x[MAX_OUTLINE], z[MAX_OUTLINE], nx[MAX_OUTLINE], nz[MAX_OUTLINE]; };

void buildOutline(Outline& o, float x0, float z0, float x1, float z1, float r)
{
    const int ARC = 8, STRAIGHT = 6;
    float cx[4] = { x1 - r, x1 - r, x0 + r, x0 + r };
    float cz[4] = { z1 - r, z0 + r, z0 + r, z1 - r };
    float a0[4] = { 90, 0, -90, -180 };	// start angle of each arc (deg)
    o.n = 0;
    for (int c = 0; c < 4; c++) {
        for (int i = 0; i <= ARC; i++) {	// quarter circle
            float a = (a0[c] - 90.0f * i / ARC) * PI / 180.0f;
            o.nx[o.n] = cosf(a); o.nz[o.n] = sinf(a);
            o.x[o.n] = cx[c] + r * o.nx[o.n]; o.z[o.n] = cz[c] + r * o.nz[o.n];
            o.n++;
        }
        int c2 = (c + 1) % 4;
        float a = (a0[c] - 90.0f) * PI / 180.0f;
        float sx = cx[c] + r * cosf(a), sz = cz[c] + r * sinf(a);
        float ex = cx[c2] + r * cosf(a0[c2] * PI / 180.0f), ez = cz[c2] + r * sinf(a0[c2] * PI / 180.0f);
        for (int i = 1; i < STRAIGHT; i++) {
            float t = (float)i / STRAIGHT;
            o.x[o.n] = lerp(sx, ex, t); o.z[o.n] = lerp(sz, ez, t);
            o.nx[o.n] = cosf(a); o.nz[o.n] = sinf(a);
            o.n++;
        }
    }
}

// is this piece of the front face inside the window
bool isWindowPiece(const Outline& o, int i)
{
    int j = (i + 1) % o.n;
    float mx = (o.x[i] + o.x[j]) / 2;
    return o.nz[i] > 0.99f && o.nz[j] > 0.99f && mx > WIN_X0 && mx < WIN_X1;
}

// mode 0: all sides, 1: skip window pieces, 2: window pieces only
void drawOutlineSides(const Outline& o, float y0, float y1, int mode = 0)
{
    glBegin(GL_QUADS);
    for (int i = 0; i < o.n; i++) {
        int j = (i + 1) % o.n;
        bool win = isWindowPiece(o, i);
        if ((mode == 1 && win) || (mode == 2 && !win)) continue;
        glNormal3f(o.nx[i], 0, o.nz[i]); glVertex3f(o.x[i], y0, o.z[i]);
        glNormal3f(o.nx[j], 0, o.nz[j]); glVertex3f(o.x[j], y0, o.z[j]);
        glNormal3f(o.nx[j], 0, o.nz[j]); glVertex3f(o.x[j], y1, o.z[j]);
        glNormal3f(o.nx[i], 0, o.nz[i]); glVertex3f(o.x[i], y1, o.z[i]);
    }
    glEnd();
}

// flat cap
void drawOutlineCap(const Outline& o, float y, bool up)
{
    glNormal3f(0, up ? 1.0f : -1.0f, 0);
    glBegin(GL_POLYGON);	// the outline is convex
    for (int i = 0; i < o.n; i++) {
        glVertex3f(o.x[i], y, o.z[i]);
    }
    glEnd();
}

void drawRoundedBox(float x0, float y0, float z0, float x1, float y1, float z1, float r)
{
    Outline o;
    buildOutline(o, x0, z0, x1, z1, r);
    drawOutlineSides(o, y0, y1);
    drawOutlineCap(o, y1, true);
    drawOutlineCap(o, y0, false);
}

// ===== Bezier curves =====
// same curve as glMap1f (Chapter 7, Lab 11), but written out
// so the point on the curve can also be used to move objects
// Reference [3]: GameDev.net, "A Practical Guide to Bezier Curves"
void bezier3(const float p0[3], const float p1[3], const float p2[3], const float p3[3],
             float t, float out[3])
{
    float u = 1 - t;
    float b0 = u * u * u, b1 = 3 * u * u * t, b2 = 3 * u * t * t, b3 = t * t * t;
    for (int k = 0; k < 3; k++) out[k] = b0 * p0[k] + b1 * p1[k] + b2 * p2[k] + b3 * p3[k];
}

void bezier2(const float p0[3], const float p1[3], const float p2[3], float t, float out[3])
{
    float u = 1 - t;
    for (int k = 0; k < 3; k++) out[k] = u * u * p0[k] + 2 * u * t * p1[k] + t * t * p2[k];
}

// tube along a Bezier curve: short cylinders, with a ball at each joint
void drawBezierTube(const float p0[3], const float p1[3], const float p2[3], const float p3[3],
                    float radius)
{
    const int N = 30;
    float a[3], b[3];
    bezier3(p0, p1, p2, p3, 0.0f, a);
    for (int i = 1; i <= N; i++) {
        bezier3(p0, p1, p2, p3, (float)i / N, b);
        drawCylinderBetween(a, b, radius);
        glPushMatrix();	// ball fills the gap at a bend
        glTranslatef(b[0], b[1], b[2]);
        glutSolidSphere(radius, 10, 8);
        glPopMatrix();
        for (int k = 0; k < 3; k++) a[k] = b[k];
    }
}

// ===== Stroke font text =====
// Reference [4]: Lighthouse3D, GLUT Tutorial, "Stroke Fonts"
float strokeWidth(const char* s)
{
    float w = 0;
    for (; *s; s++) w += glutStrokeWidth(GLUT_STROKE_ROMAN, *s);
    return w;
}

// text centred on x = 0 in the X-Y plane
void drawStrokeText(const char* s, float height, float lineWidth)
{
    float sc = height / 100.0f;	// Roman capitals are about 100 units high
    glPushMatrix();
    glScalef(sc, sc, sc);
    glTranslatef(-strokeWidth(s) / 2, 0, 0);
    glLineWidth(lineWidth);
    for (; *s; s++) glutStrokeCharacter(GLUT_STROKE_ROMAN, *s);
    glLineWidth(1.0f);
    glPopMatrix();
}

void drawBitmapText(float x, float y, const char* s, void* font)
{
    glRasterPos2f(x, y);
    for (; *s; s++) glutBitmapCharacter(font, *s);
}

// ===== 4. Textures =====
// wood floor photo, loaded like Example "3D Object - Texture Image"
// Reference [1]: stb_image.h; [5]: ambientCG "WoodFloor051" (CC0), resized to 512 x 512
GLuint loadFloorTexture(const char* filename)
{
    int width = 0, height = 0, channels = 0;
    stbi_uc* image = stbi_load(filename, &width, &height, &channels, 3);
    if (!image) { printf("Could not load %s (plain floor colour used)\n", filename); return 0; }
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);	// tile across the floor
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, 3, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
    stbi_image_free(image);
    return texture;
}

// load a PNG with alpha (RGBA) using stb_image
// Reference [1]: stb_image.h; [6]: LearnOpenGL, "Blending"
// the two PNG images were made with the WenQuanYi Zen Hei font [7]
GLuint loadPNG(const char* path, float* aspect)
{
    int width = 0, height = 0, channels = 0;
    stbi_uc* image = stbi_load(path, &width, &height, &channels, 4);	// 4 = keep the alpha channel
    if (!image) { printf("Could not load %s (only the English text will be shown)\n", path); return 0; }
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
    *aspect = (float)width / height;
    stbi_image_free(image);
    return texture;
}

// textured quad on the panel (X-Z plane)
void drawTexQuadXZ(GLuint tex, float cx, float cz, float w, float h, float y, float alpha)
{
    if (!tex || alpha <= 0.0f) return;
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, tex);
    glColor4f(1, 1, 1, alpha);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex3f(cx - w / 2, y, cz - h / 2);	// image top = raised edge
    glTexCoord2f(1, 0); glVertex3f(cx + w / 2, y, cz - h / 2);
    glTexCoord2f(1, 1); glVertex3f(cx + w / 2, y, cz + h / 2);
    glTexCoord2f(0, 1); glVertex3f(cx - w / 2, y, cz + h / 2);
    glEnd();
    glDisable(GL_TEXTURE_2D);
}

// textured quad on the phone (X-Y plane)
void drawTexQuadXY(GLuint tex, float cx, float cy, float w, float h, float z, float alpha)
{
    if (!tex || alpha <= 0.0f) return;
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, tex);
    glColor4f(1, 1, 1, alpha);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 1); glVertex3f(cx - w / 2, cy - h / 2, z);
    glTexCoord2f(1, 1); glVertex3f(cx + w / 2, cy - h / 2, z);
    glTexCoord2f(1, 0); glVertex3f(cx + w / 2, cy + h / 2, z);
    glTexCoord2f(0, 0); glVertex3f(cx - w / 2, cy + h / 2, z);
    glEnd();
    glDisable(GL_TEXTURE_2D);
}

// ===== 5. Handwriting =====
float gHwX[HW_NUM_POINTS], gHwZ[HW_NUM_POINTS];	// stroke points on the panel
float gHwS[HW_NUM_POINTS];	// length written when the pen reaches this point
float gHwTotal = 0.0f;

// map handwriting coordinates onto the panel screen
float hwX(float u) { return -11.5f + u * 7.7f; }
float hwZ(float v) { return -(12.8f + v * 8.4f); }

// stroke points are joined with straight lines
// Reference [2]: Make Me a Hanzi (stroke data)
void buildHandwriting()
{
    float s = 0;
    for (int k = 0; k < HW_NUM_STROKES; k++) {
        int first = HW_STROKES[k][0], cnt = HW_STROKES[k][1];
        for (int i = first; i < first + cnt; i++) {
            gHwX[i] = hwX(HW_POINTS[i][0]);
            gHwZ[i] = hwZ(HW_POINTS[i][1]);
            if (i > first) {
                float dx = gHwX[i] - gHwX[i - 1], dz = gHwZ[i] - gHwZ[i - 1];
                s += sqrtf(dx * dx + dz * dz);
            }
            gHwS[i] = s;
        }
        s += 2.0f;	// the pen lift between strokes takes time too
    }
    gHwTotal = s;
}

// draw the strokes written so far with GL_LINE_STRIP (Lab 3)
void drawHandwriting(float upTo, float y, float alpha)
{
    if (alpha <= 0) return;
    glColor4f(0.16f, 0.12f, 0.10f, alpha);
    glLineWidth(3.0f);
    for (int k = 0; k < HW_NUM_STROKES; k++) {
        int first = HW_STROKES[k][0], cnt = HW_STROKES[k][1];
        if (gHwS[first] > upTo) break;
        glBegin(GL_LINE_STRIP);
        for (int i = first; i < first + cnt; i++) {
            if (gHwS[i] <= upTo) glVertex3f(gHwX[i], y, gHwZ[i]);
            else {	// the pen is in the middle of this line: draw part of it
                float t = (upTo - gHwS[i - 1]) / (gHwS[i] - gHwS[i - 1]);
                glVertex3f(lerp(gHwX[i - 1], gHwX[i], t), y, lerp(gHwZ[i - 1], gHwZ[i], t));
                break;
            }
        }
        glEnd();
    }
    glLineWidth(1.0f);
}

// ===== 6. Kinematics =====
void trayCentre(float deg, float* x, float* z)
{
    float t = deg * PI / 180.0f;	// glRotatef(deg,0,1,0) turns +X into (cos t, 0, -sin t)
    *x = PIVOT_X + ARM_LEN * cosf(t);
    *z = PIVOT_Z - ARM_LEN * sinf(t);
}
float armBottomY() { return STAGE1_Y0 + STAGE2_OFF + STAGE2_LEN + gLift; }	// 34 + lift
float trayBottomY() { return armBottomY() + ARM_THICK + POST_H; }	// 40 + lift

// panel slides towards the bed, then turns to face the patient
float panelSlide() { return PANEL_SLIDE * smoothStep(gPanelOut / 0.6f); }
float panelYaw() { return -90.0f * smoothStep((gPanelOut - 0.35f) / 0.65f); }
float panelRaise() { return PANEL_RAISE * smoothStep(gPanelOut / 0.3f); }

// ===== 7. Animation =====

// a phase moves a value from -> to with smoothstep
struct Phase { float* v; float from, to, dur, t; };
Phase gMechPh = { NULL, 0, 0, 0, 0 }, gComPh = { NULL, 0, 0, 0, 0 };

void startPhase(Phase& p, float* v, float to, float duration)
{
    p.v = v; p.from = v ? *v : 0; p.to = to; p.dur = duration; p.t = 0;
}

bool runPhase(Phase& p, float dt)	// true when finished
{
    p.t += dt;
    float k = (p.dur > 0) ? clamp01(p.t / p.dur) : 1.0f;
    if (p.v) *p.v = p.from + (p.to - p.from) * smoothStep(k);
    return k >= 1.0f;
}

// medication sequence
enum MechState { M_STANDBY, M_ALERT, M_CLOSE_PANEL, M_STOW_PANEL, M_ROTATE_MED, M_OPEN_DOOR, M_PILL,
                 M_CLOSE_DOOR, M_LIFT, M_ROTATE_TO_BED, M_DELIVERED, M_MEASURE, M_RETURN, M_LOWER };
MechState gMech = M_STANDBY;

const float LIFT_SPEED = 12.0f, SWING_SPEED = 25.0f, PANEL_SPEED = 45.0f;

void enterMech(MechState s)
{
    gMech = s;
    switch (s) {
    case M_ALERT: strcpy(gMessage, "Medication reminder"); gPillInCup = false; gOxiShow = 0; gPhoneHealth = false;
        startPhase(gMechPh, NULL, 0, 1.5f); break;
    case M_CLOSE_PANEL: gPanelTarget = 0; startPhase(gMechPh, &gPanelDeg, 0, gPanelDeg / PANEL_SPEED); break;
    case M_STOW_PANEL: startPhase(gMechPh, &gPanelOut, 0, 2.0f * gPanelOut); break;
    case M_ROTATE_MED: strcpy(gMessage, "Preparing medication");
        startPhase(gMechPh, &gTurnDeg, gTurnDeg + 60.0f, 1.6f); break;
    case M_OPEN_DOOR: startPhase(gMechPh, &gDoorDeg, 70.0f, 0.6f); break;
    case M_PILL: gPillMoving = true; startPhase(gMechPh, NULL, 0, 2.2f); break;
    case M_CLOSE_DOOR: gPillMoving = false; gPillInCup = true;
        startPhase(gMechPh, &gDoorDeg, 0.0f, 0.5f); break;
    case M_LIFT: strcpy(gMessage, "Bringing it within reach");
        startPhase(gMechPh, &gLift, LIFT_MAX, (LIFT_MAX - gLift) / LIFT_SPEED); break;
    case M_ROTATE_TO_BED: startPhase(gMechPh, &gArmDeg, DELIVER_DEG, (DOCK_DEG - DELIVER_DEG) / SWING_SPEED); break;
    case M_DELIVERED: strcpy(gMessage, "Medication Delivered");
        startPhase(gMechPh, NULL, 0, 3.5f); break;
    case M_MEASURE: strcpy(gMessage, "Pulse oximeter: place a finger in the clip");
        gOxiShow = 0; gSyncT = -1; startPhase(gMechPh, NULL, 0, 13.6f); break;
    case M_RETURN: gMessage[0] = '\0'; gSyncT = -1;
        startPhase(gMechPh, &gArmDeg, DOCK_DEG, (DOCK_DEG - DELIVER_DEG) / SWING_SPEED); break;
    case M_LOWER: startPhase(gMechPh, &gLift, 0.0f, LIFT_MAX / LIFT_SPEED); break;
    case M_STANDBY: break;
    }
}

// pill path: pocket -> door -> chute -> cup
void updatePillPosition(float k)	// k = 0..1 over the whole pill phase
{
    float pa = DOOR_ANG * PI / 180.0f;
    float P0[3] = { TT_CX + TT_POCKET_R * cosf(pa), TT_Y + 0.6f, TT_CZ + TT_POCKET_R * sinf(pa) };
    float P1[3] = { DOOR_X, TT_Y + 0.6f, BODY_HALF_D - 1.0f };
    float P4[3] = { DOCK_X + CUP_DX, trayBottomY() + TRAY_THICK + 1.2f, DOCK_Z + CUP_DZ };
    float T[3] = { CHUTE_OUT[0] + SPOUT_LEN, CHUTE_OUT[1], CHUTE_OUT[2] };	// spout tip
    float N[3] = { T[0], CHUTE_OUT[1] - 1.1f, T[2] };	// nozzle exit
    if (k < 0.3f) {	// slide out of the pocket
        float t = k / 0.3f;
        for (int i = 0; i < 3; i++) gPillPos[i] = lerp(P0[i], P1[i], t);
    } else if (k < 0.35f) {	// through the door
        float t = (k - 0.3f) / 0.05f;
        for (int i = 0; i < 3; i++) gPillPos[i] = lerp(P1[i], CHUTE_IN[i], t);
    } else if (k < 0.65f) {	// roll down the chute
        float t = (k - 0.35f) / 0.3f;
        t = t * t;	// speeds up (gravity)
        for (int i = 0; i < 3; i++) gPillPos[i] = lerp(CHUTE_IN[i], CHUTE_OUT[i], t);
    } else if (k < 0.8f) {	// through the spout
        float t = (k - 0.65f) / 0.15f;	// quadratic Bezier elbow
        bezier2(CHUTE_OUT, T, N, t, gPillPos);
    } else {	// drop straight into the cup
        float t = (k - 0.8f) / 0.2f;
        t = t * t;
        for (int i = 0; i < 3; i++) gPillPos[i] = lerp(N[i], P4[i], t);
    }
}

void updateMech(float dt)
{
    if (gMech == M_STANDBY) return;
    bool done = runPhase(gMechPh, dt);
    if (gMech == M_PILL) updatePillPosition(clamp01(gMechPh.t / gMechPh.dur));
    if (gMech == M_MEASURE) {
        // time line (s): 0.4-3.4 clip opens and closes, 3.4 measuring, 5.4 reading,
        // 6.6-8.6 data flies to the phone, then the phone card stays until 13.6
        float t = gMechPh.t;
        gOxiOpen = smoothStep((t - 0.4f) / 1.0f) * (1.0f - smoothStep((t - 2.6f) / 0.8f));
        if (t > 3.4f && gOxiShow == 0) { gOxiShow = 1; strcpy(gMessage, "Measuring  (simulated)"); }
        if (t > 5.4f && gOxiShow == 1) { gOxiShow = 2; strcpy(gMessage, "SpO2 98 %   Pulse 72 bpm   (simulated reading)"); }
        if (t > 6.6f && t < 8.6f) {
            if (gSyncT < 0) strcpy(gMessage, "Sharing today's update with family");	// first frame
            gSyncT = (t - 6.6f) / 2.0f;
        } else gSyncT = -1;
        if (t > 8.6f && !gPhoneHealth) { gPhoneHealth = true; strcpy(gMessage, "Family received the health update"); }
    }
    if (!done) return;
    switch (gMech) {
    case M_ALERT:	// close and stow the panel first if needed
        if (gPanelDeg > 0.0f) enterMech(M_CLOSE_PANEL);
        else if (gPanelOut > 0.0f) enterMech(M_STOW_PANEL);
        else enterMech(M_ROTATE_MED);
        break;
    case M_CLOSE_PANEL: enterMech(gPanelOut > 0.0f ? M_STOW_PANEL : M_ROTATE_MED); break;
    case M_STOW_PANEL: enterMech(M_ROTATE_MED); break;
    case M_ROTATE_MED: enterMech(M_OPEN_DOOR); break;
    case M_OPEN_DOOR: enterMech(M_PILL); break;
    case M_PILL: enterMech(M_CLOSE_DOOR); break;
    case M_CLOSE_DOOR: enterMech(M_LIFT); break;
    case M_LIFT: enterMech(M_ROTATE_TO_BED); break;
    case M_ROTATE_TO_BED: enterMech(M_DELIVERED); break;
    case M_DELIVERED: enterMech(M_MEASURE); break;
    case M_MEASURE: enterMech(M_RETURN); break;
    case M_RETURN: enterMech(M_LOWER); break;
    case M_LOWER: gMech = M_STANDBY; break;
    default: break;
    }
}

// message sequence
enum ComState { C_IDLE, C_OPEN, C_TILT, C_SCREEN, C_WRITE, C_PAUSE, C_TRANSFORM, C_SEND, C_RECEIVE,
                C_REPLY, C_RETURN, C_SHOW_REPLY, C_SLOGAN };
ComState gCom = C_IDLE;

void enterCom(ComState s)
{
    gCom = s;
    switch (s) {
    case C_OPEN: gPanelTarget = PANEL_OPEN_DEG;
        gScreenOn = 0; gWriteLen = 0; gInkAlpha = 1; gCleanAlpha = 0; gReplyAlpha = 0;
        gPhoneStage = 0; gSloganAlpha = 0;
        strcpy(gMessage, "Writing panel swings to the bedside");
        startPhase(gComPh, &gPanelOut, 1.0f, 2.6f * (1.0f - gPanelOut)); break;
    case C_TILT: startPhase(gComPh, &gPanelDeg, PANEL_OPEN_DEG, (PANEL_OPEN_DEG - gPanelDeg) / PANEL_SPEED); break;
    case C_SCREEN: startPhase(gComPh, &gScreenOn, 1.0f, 0.8f); break;
    case C_WRITE: strcpy(gMessage, "Writing by hand"); startPhase(gComPh, &gWriteLen, gHwTotal, 6.0f); break;
    case C_PAUSE: startPhase(gComPh, NULL, 0, 0.7f); break;
    case C_TRANSFORM: gMessage[0] = '\0'; startPhase(gComPh, &gCleanAlpha, 1.0f, 1.6f); break;
    case C_SEND: strcpy(gMessage, "Sending to family"); gParticleT = 0; gParticleBack = false;
        startPhase(gComPh, &gParticleT, 1.0f, 2.4f); break;
    case C_RECEIVE: gParticleT = -1; gPhoneStage = 1; strcpy(gMessage, "Message received");
        startPhase(gComPh, NULL, 0, 3.4f); break;
    case C_REPLY: gPhoneStage = 2; strcpy(gMessage, "Family replied"); startPhase(gComPh, NULL, 0, 2.0f); break;
    case C_RETURN: gParticleT = 0; gParticleBack = true; gMessage[0] = '\0';
        startPhase(gComPh, &gParticleT, 1.0f, 2.4f); break;
    case C_SHOW_REPLY: gParticleT = -1; startPhase(gComPh, &gReplyAlpha, 1.0f, 1.5f); break;
    case C_SLOGAN: startPhase(gComPh, &gSloganAlpha, 1.0f, 1.5f); break;
    case C_IDLE: break;
    }
}

void updateCom(float dt)
{
    float phoneTarget = (gCom >= C_SEND && gCom <= C_SHOW_REPLY) ? 1.0f : 0.0f;
    if (gCom == C_SEND && gParticleT < 0.55f) phoneTarget = 0.0f;	// phone slides in when the particle is halfway
    if (gMech == M_MEASURE && gMechPh.t > 7.6f) phoneTarget = 1.0f;	// health data on its way
    gPhoneSlide += (phoneTarget - gPhoneSlide) * fminf(1.0f, dt * 4.0f);
    if (gCom == C_TRANSFORM) gInkAlpha = 1.0f - gCleanAlpha;	// cross-fade

    if (gCom == C_IDLE) return;
    if (!runPhase(gComPh, dt)) return;
    switch (gCom) {
    case C_OPEN: enterCom(C_TILT); break;
    case C_TILT: enterCom(C_SCREEN); break;
    case C_SCREEN: enterCom(C_WRITE); break;
    case C_WRITE: enterCom(C_PAUSE); break;
    case C_PAUSE: enterCom(C_TRANSFORM); break;
    case C_TRANSFORM: enterCom(C_SEND); break;
    case C_SEND: enterCom(C_RECEIVE); break;
    case C_RECEIVE: enterCom(C_REPLY); break;
    case C_REPLY: enterCom(C_RETURN); break;
    case C_RETURN: enterCom(C_SHOW_REPLY); break;
    case C_SHOW_REPLY: enterCom(C_SLOGAN); break;
    case C_SLOGAN: gCom = C_IDLE; break;	// panel stays open showing the reply
    default: break;
    }
}

bool mechDocked() { return gMech == M_STANDBY && gLift == 0.0f && gArmDeg == DOCK_DEG; }

void startMedication()
{
    if (gMech != M_STANDBY) return;
    if (gCom != C_IDLE) { strcpy(gMessage, "Please wait: message in progress"); return; }
    gExplodeTarget = 0; if (gView == 5) gView = 4;
    gReplyAlpha = 0; gCleanAlpha = 0; gSloganAlpha = 0;
    enterMech(M_ALERT);
}

void startOxygenIntro()
{
    gO2 = true; gDemo = 1; gDemoT = 0;
    strcpy(gMessage, "Oxygen concentrator on  -  2.0 L/min (simulated)");
}

void startMessage()
{
    if (!mechDocked()) { strcpy(gMessage, "Panel locked: arm is moving"); return; }
    if (gCom != C_IDLE) return;
    gExplodeTarget = 0; if (gView == 5) gView = 4;
    enterCom(C_OPEN);
}

void updateAnimation(float dt)
{
    gTime += dt;
    updateMech(dt);
    updateCom(dt);

    // key P moves the panel when nothing else does
    if (gMech == M_STANDBY && gCom == C_IDLE) {
        float step = PANEL_SPEED * dt;
        if (gPanelDeg < gPanelTarget) gPanelDeg = fminf(gPanelDeg + step, gPanelTarget);
        if (gPanelDeg > gPanelTarget) gPanelDeg = fmaxf(gPanelDeg - step, gPanelTarget);
    }
    if (gPanelDeg < 1.0f) gScreenOn = fmaxf(0.0f, gScreenOn - dt);	// screen off when closed
    if (gCom == C_IDLE && gDemo == 0) gSloganAlpha = fmaxf(0.0f, gSloganAlpha - dt * 0.2f);

    // SPACE demo: oxygen, medication, message
    if (gDemo == 1) {
        gDemoT += dt;
        if (gDemoT > 5.5f) { gDemo = 2; gMessage[0] = '\0'; startMedication(); }
    }
    else if (gDemo == 2 && gMech == M_STANDBY) { gDemo = 3; startMessage(); }
    else if (gDemo == 3 && gCom == C_IDLE) gDemo = 0;

    gO2Level += ((gO2 ? 1.0f : 0.0f) - gO2Level) * fminf(1.0f, dt * 1.5f);

    gExplode += (gExplodeTarget - gExplode) * fminf(1.0f, dt * 3.0f);

    // SPACE demo: turn the camera to see the writing panel, then back
    if (gDemo == 3) {
        float target = (gCom >= C_TILT && gCom <= C_SHOW_REPLY) ? -45.0f : 30.0f;
        gYaw += (target - gYaw) * fminf(1.0f, dt * 3.0f);
    }
}

void timer(int value)
{
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - gLastMs) / 1000.0f;
    gLastMs = now;
    if (dt > 0.1f) dt = 0.1f;	// no big jump after the window was moved
    updateAnimation(dt);
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

// ===== 8. Models =====

// exploded view offsets (key 5)
float exMid() { return 16.0f * gExplode; }
float exPanel() { return 34.0f * gExplode; }
float exStage1() { return 10.0f * gExplode; }
float exStage2() { return 20.0f * gExplode; }
float exArm() { return 30.0f * gExplode; }
float exTray() { return 40.0f * gExplode; }

// room
void drawFloor()
{
    if (gTexWood) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, gTexWood); glColor3f(1, 1, 1); }
    else glColor3f(0.68f, 0.57f, 0.46f);	// no image: plain wood colour
    glNormal3f(0, 1, 0);
    const float S = 1.0f / 110.0f;	// one texture tile = 110 cm
    glBegin(GL_QUADS);
    glTexCoord2f(WALL_X * S, WALL_Z * S); glVertex3f(WALL_X, 0, WALL_Z);
    glTexCoord2f(WALL_X * S, 200 * S); glVertex3f(WALL_X, 0, 200);
    glTexCoord2f(200 * S, 200 * S); glVertex3f(200, 0, 200);
    glTexCoord2f(200 * S, WALL_Z * S); glVertex3f(200, 0, WALL_Z);
    glEnd();
    glDisable(GL_TEXTURE_2D);
}

void drawWalls()
{
    setShine(0.0f, 1);
    setColor(0.80f, 0.77f, 0.72f);
    glNormal3f(0, 0, 1);	// back wall
    glBegin(GL_QUADS);
    glVertex3f(WALL_X, 0, WALL_Z); glVertex3f(200, 0, WALL_Z);
    glVertex3f(200, 230, WALL_Z); glVertex3f(WALL_X, 230, WALL_Z);
    glEnd();
    glNormal3f(1, 0, 0);	// left wall
    glBegin(GL_QUADS);
    glVertex3f(WALL_X, 0, WALL_Z); glVertex3f(WALL_X, 230, WALL_Z);
    glVertex3f(WALL_X, 230, 200); glVertex3f(WALL_X, 0, 200);
    glEnd();
    setColor(0.30f, 0.28f, 0.26f);	// skirting boards
    drawBox(WALL_X, 0, WALL_Z, 200, 8, WALL_Z + 1.5f);
    drawBox(WALL_X, 0, WALL_Z, WALL_X + 1.5f, 8, 200);
}

void drawBed()
{
    float x0 = BED_EDGE_X - BED_W, x1 = BED_EDGE_X;
    setShine(0.1f, 10);
    setColor(0.30f, 0.23f, 0.18f);	// frame and legs
    drawBox(x0, 30, BED_Z0, x1, 40, BED_Z1);
    for (int i = 0; i < 4; i++) {
        float lx = (i % 2) ? x1 - 5 : x0, lz = (i / 2) ? BED_Z1 - 5 : BED_Z0;
        drawBox(lx, 0, lz, lx + 5, 30, lz + 5);
    }
    drawRoundedBox(x0 - 1, 0, BED_Z0 - 5, x1 + 1, 50, BED_Z0, 1.0f);	// headboard base
    drawRoundedBox(x0 - 1, 50, BED_Z0 - 5, x1 + 1, 100, BED_Z0 + 1, 3.0f);
    setColor(0.97f, 0.97f, 0.95f);	// mattress
    drawRoundedBox(x0 + 1, 40, BED_Z0 + 1, x1 - 1, MATTRESS_TOP, BED_Z1 - 1, 5.0f);
    setColor(0.97f, 0.97f, 0.96f);	// pillow
    drawRoundedBox(x0 + 18, MATTRESS_TOP, BED_Z0 + 8, x1 - 18, MATTRESS_TOP + 9, BED_Z0 + 40, 6.0f);
    if (gShadowPass) return;

    // blanket
    setColor(0.88f, 0.86f, 0.81f);
    float bz0 = BED_Z0 + 55, by = MATTRESS_TOP + 1.5f;
    glBegin(GL_QUADS);
    glNormal3f(0, 1, 0);
    glVertex3f(x0 - 2, by, bz0);
    glVertex3f(x0 - 2, by, BED_Z1 + 1);
    glVertex3f(x1 + 2, by, BED_Z1 + 1);
    glVertex3f(x1 + 2, by, bz0);
    glNormal3f(1, 0, 0);	// side drop towards the device
    glVertex3f(x1 + 2, by, bz0);
    glVertex3f(x1 + 2, by, BED_Z1 + 1);
    glVertex3f(x1 + 2, 44, BED_Z1 + 1);
    glVertex3f(x1 + 2, 44, bz0);
    glNormal3f(-1, 0, 0);
    glVertex3f(x0 - 2, by, bz0);
    glVertex3f(x0 - 2, by, BED_Z1 + 1);
    glVertex3f(x0 - 2, 44, BED_Z1 + 1);
    glVertex3f(x0 - 2, 44, bz0);
    glEnd();

    // bed runner
    setShine(0.05f, 5);
    setColor(0.24f, 0.24f, 0.26f);
    drawBox(x0 - 2.5f, 43.5f, 72, x1 + 2.5f, by + 0.6f, 102);
    setColor(0.76f, 0.66f, 0.50f);
    drawBox(x0 - 2.7f, 43.5f, 96, x1 + 2.7f, by + 0.7f, 97.2f);
}

// device housing
void drawColumnMount()
{
    setShine(0.3f, 30);
    setColor(0.20f, 0.21f, 0.23f);	// shared plinth
    drawRoundedBox(PLINTH_X0, 0, PLINTH_Z0, PLINTH_X1, PLINTH_H, PLINTH_Z1, 3.0f);
    setColor(0.94f, 0.93f, 0.91f);	// rear "spine" fairing
    drawRoundedBox(BODY_HALF_W - 3.0f, PLINTH_H, PIVOT_Z - R_SLEEVE, PIVOT_X, SPINE_TOP,
                   -BODY_HALF_D + 3.0f, 2.0f);
    setColor(0.20f, 0.21f, 0.23f);	// collar on top of the sleeve
    glPushMatrix();
    glTranslatef(PIVOT_X, 0, PIVOT_Z);
    drawCylinderY(R_SLEEVE + 0.8f, SPINE_TOP - 1.5f, SPINE_TOP + 0.5f);
    glPopMatrix();
}

void drawOxygenModule()
{
    setShine(0.35f, 40);
    setColor(0.94f, 0.93f, 0.91f);
    drawRoundedBox(-BODY_HALF_W, PLINTH_H, -BODY_HALF_D, BODY_HALF_W, OXYGEN_TOP, BODY_HALF_D, BODY_R);

    float zf = BODY_HALF_D;	// front face
    setColor(0.22f, 0.23f, 0.25f);	// ventilation grille: 7 slots
    for (int i = 0; i < 7; i++)
        drawBox(2.0f, 8.0f + i * 2.6f, zf - 0.3f, 17.0f, 9.2f + i * 2.6f, zf + 0.25f);
    setColor(0.76f, 0.66f, 0.50f);	// accent strip
    drawBox(-BODY_HALF_W + 3, OXYGEN_TOP - 2.2f, zf - 0.2f, BODY_HALF_W - 3, OXYGEN_TOP - 1.2f, zf + 0.3f);

    // control knob
    glPushMatrix();
    glTranslatef(-9.5f, 31.0f, zf);
    glRotatef(90, 1, 0, 0);
    setColor(0.75f, 0.76f, 0.78f);
    drawCylinderY(2.6f, 0.0f, 2.0f);
    setColor(0.76f, 0.66f, 0.50f);
    drawBox(-0.3f, 2.0f, -2.0f, 0.3f, 2.3f, 0.0f);	// pointer mark
    glPopMatrix();

    // oxygen display
    setShine(0.8f, 90);
    setColor(0.08f, 0.09f, 0.10f);
    drawRoundedBox(2.0f, 27.3f, zf - 1.0f, 17.0f, 34.7f, zf + 0.3f, 1.0f);
    setShine(0.35f, 40);
    if (!gShadowPass) {
        glNormal3f(0, 0, 1);
        setColor(0.76f, 0.66f, 0.50f);	// product name, engraved look
        glPushMatrix(); glTranslatef(0, 35.6f, zf + 0.05f);
        drawStrokeText("WITHIN REACH", 1.3f, 1.2f); glPopMatrix();
        if (gO2Level > 0.01f) {
            float L = gO2Level, z = zf + 0.35f;
            glDisable(GL_LIGHTING);
            glColor3f(0.40f * L, 0.85f * L, 0.82f * L);
            glPushMatrix(); glTranslatef(6.3f, 29.6f, z);
            drawStrokeText("O2", 3.4f, 2.0f); glPopMatrix();
            glPushMatrix(); glTranslatef(13.2f, 31.6f, z);
            drawStrokeText("2.0", 1.9f, 1.6f); glPopMatrix();
            glPushMatrix(); glTranslatef(13.2f, 29.7f, z);
            drawStrokeText("L/min", 0.85f, 1.0f); glPopMatrix();
            for (int i = 0; i < 8; i++)	// flow bar
                drawBox(3.6f + i * 1.55f, 28.0f, z - 0.05f, 4.6f + i * 1.55f, 28.5f, z);
            glEnable(GL_LIGHTING);
        }
    }

    // bottle holder
    setColor(0.20f, 0.21f, 0.23f);
    glPushMatrix();
    glTranslatef(-12.0f, 0, zf + 4.0f);
    drawCylinderY(4.6f, 6.0f, 7.5f);
    glPopMatrix();
    drawBox(-14.0f, 6.0f, zf - 0.2f, -10.0f, 7.5f, zf + 1.5f);
}

// medication chamber (the window is drawn later, transparent)
void drawMedicationChamber()
{
    Outline o;
    buildOutline(o, -BODY_HALF_W, -BODY_HALF_D, BODY_HALF_W, BODY_HALF_D, BODY_R);
    glPushMatrix();
    glTranslatef(0, exMid(), 0);
    setShine(0.35f, 40);
    setColor(0.92f, 0.91f, 0.89f);
    drawOutlineSides(o, OXYGEN_TOP, BODY_TOP, 1);
    drawOutlineCap(o, BODY_TOP, true);
    setColor(0.30f, 0.31f, 0.33f);	// dark floor inside
    drawOutlineCap(o, OXYGEN_TOP + 0.05f, true);
    setColor(0.76f, 0.66f, 0.50f);	// window frame
    drawBox(WIN_X0, OXYGEN_TOP, BODY_HALF_D - 0.4f, WIN_X1, OXYGEN_TOP + 1.2f, BODY_HALF_D + 0.4f);
    drawBox(WIN_X0, BODY_TOP - 0.6f, BODY_HALF_D - 0.4f, WIN_X1, BODY_TOP, BODY_HALF_D + 0.4f);

    // turntable
    glPushMatrix();
    glTranslatef(TT_CX, 0, TT_CZ);
    setColor(0.70f, 0.71f, 0.73f);
    drawCylinderY(2.5f, OXYGEN_TOP, TT_Y);
    glRotatef(-gTurnDeg, 0, 1, 0);	// pocket k sits at angle k*60 + gTurnDeg
    setColor(0.96f, 0.95f, 0.92f);
    drawCylinderY(TT_R, TT_Y - 1.0f, TT_Y);
    setColor(0.76f, 0.66f, 0.50f);
    drawCylinderY(3.0f, TT_Y, TT_Y + TT_WALL + 0.5f);
    for (int k = 0; k < 6; k++) {
        glPushMatrix();
        glRotatef(-(k * 60.0f + 30.0f), 0, 1, 0);	// walls between the pockets
        setColor(0.88f, 0.88f, 0.86f);
        drawBox(3.0f, TT_Y, -0.3f, TT_R, TT_Y + TT_WALL, 0.3f);
        glPopMatrix();
        float a = k * 60.0f * PI / 180.0f;
        if (k > 0) {	// one pill in each pocket (pocket 0 starts empty, at the door)
            glPushMatrix();
            glTranslatef(TT_POCKET_R * cosf(a), TT_Y + 0.6f, TT_POCKET_R * sinf(a));
            glScalef(1.6f, 0.7f, 0.8f);
            setColor(0.98f, 0.92f, 0.80f);
            glutSolidSphere(0.6, 12, 8);
            glPopMatrix();
        }
    }
    setColor(0.96f, 0.95f, 0.92f);	// outer rim
    glPushMatrix(); glTranslatef(0, TT_Y, 0); glRotatef(-90, 1, 0, 0);
    drawTube(TT_R, TT_R, TT_WALL, 40); glPopMatrix();
    glPopMatrix();

    // dispensing door
    glPushMatrix();
    glTranslatef(DOOR_X, DOOR_Y + 1.5f, BODY_HALF_D + 0.2f);
    glRotatef(-gDoorDeg, 1, 0, 0);	// swings outwards
    setColor(0.76f, 0.66f, 0.50f);
    drawBox(-2.2f, -3.0f, 0, 2.2f, 0, 0.5f);
    glPopMatrix();
    glPopMatrix();
}

void drawTransparentHousingParts()
{
    Outline o;
    buildOutline(o, -BODY_HALF_W, -BODY_HALF_D, BODY_HALF_W, BODY_HALF_D, BODY_R);
    glPushMatrix();
    glTranslatef(0, exMid(), 0);
    setShine(0.9f, 90);
    glColor4f(0.80f, 0.90f, 0.95f, 0.22f);	// chamber window
    drawOutlineSides(o, OXYGEN_TOP + 1.2f, BODY_TOP - 0.6f, 2);
    glColor4f(0.55f, 0.78f, 0.95f, 0.50f);	// glass chute
    drawCylinderBetween(CHUTE_IN, CHUTE_OUT, CHUTE_R);
    glPopMatrix();

    glPushMatrix();	// humidifier bottle with water
    glTranslatef(-12.0f, 0, BODY_HALF_D + 4.0f);
    glColor4f(0.55f, 0.75f, 0.90f, 0.45f);
    drawCylinderY(3.4f, 7.8f, 16.0f);
    glColor4f(0.90f, 0.95f, 1.0f, 0.30f);
    drawCylinderY(4.0f, 7.6f, 22.0f);
    glColor4f(0.20f, 0.21f, 0.23f, 1.0f);
    drawCylinderY(2.0f, 22.0f, 24.5f);
    glPopMatrix();
    setShine(0.3f, 30);
}

// telescopic spout, extension = door angle / 70
float spoutExt() { return SPOUT_LEN * clamp01(gDoorDeg / 70.0f); }

void drawChuteFrame()
{
    glPushMatrix();
    glTranslatef(0, exMid(), 0);
    float e = spoutExt();
    float a[3] = { CHUTE_OUT[0] - 1.5f, CHUTE_OUT[1], CHUTE_OUT[2] };
    float b[3] = { CHUTE_OUT[0] + e, CHUTE_OUT[1], CHUTE_OUT[2] };
    setShine(0.7f, 80);
    setColor(0.72f, 0.73f, 0.75f);
    drawCylinderBetween(a, b, CHUTE_R * 0.9f);
    glPushMatrix();
    glTranslatef(b[0], 0, b[2]);
    drawCylinderY(CHUTE_R * 0.9f, CHUTE_OUT[1] - 1.1f, CHUTE_OUT[1] + 0.9f);	// nozzle
    glPopMatrix();
    setShine(0.35f, 40);
    glPopMatrix();
}

// oxygen tube: 6 cubic Bezier pieces from the bottle to the pillow
const int O2_SEGS = 6;
const float O2_PTS[O2_SEGS][4][3] = {
    { { -12.0f, 24.0f, 26.5f }, { -12.0f, 46.0f, 28.0f }, { -16.0f, 58.7f, 30.0f }, { -24.0f, 57.8f, 30.0f } },
    { { -24.0f, 57.8f, 30.0f }, { -32.0f, 57.4f, 30.0f }, { -44.0f, 57.4f, 2.0f }, { -50.0f, 57.4f, -8.0f } },
    { { -50.0f, 57.4f, -8.0f }, { -53.0f, 57.5f, -15.0f }, { -55.5f, 56.4f, -19.0f }, { -57.0f, 55.65f, -25.0f } },
    { { -57.0f, 55.65f, -25.0f }, { -57.2f, 56.5f, -29.0f }, { -57.4f, 62.0f, -29.4f }, { -57.5f, 64.4f, -29.4f } },
    { { -57.5f, 64.4f, -29.4f }, { -57.6f, 65.0f, -29.4f }, { -57.8f, 64.75f, -30.6f }, { -57.9f, 64.6f, -32.0f } },
    { { -57.9f, 64.6f, -32.0f }, { -58.0f, 64.6f, -35.5f }, { -58.0f, 64.6f, -38.5f }, { -58.0f, 64.6f, -42.0f } } };

// point on the tube, s = 0 .. 1
void oxygenTubePoint(float s, float out[3])
{
    float x = clamp01(s) * O2_SEGS;
    int k = (int)x; if (k >= O2_SEGS) k = O2_SEGS - 1;
    bezier3(O2_PTS[k][0], O2_PTS[k][1], O2_PTS[k][2], O2_PTS[k][3], x - k, out);
}

void drawOxygenTube()
{
    setShine(0.6f, 60);
    setColor(0.86f, 0.92f, 0.94f);
    for (int k = 0; k < O2_SEGS; k++)
        drawBezierTube(O2_PTS[k][0], O2_PTS[k][1], O2_PTS[k][2], O2_PTS[k][3], 0.55f);
    // nasal cannula
    glPushMatrix();
    glTranslatef(-68.0f, MATTRESS_TOP + 9.45f, -42.0f);
    glPushMatrix(); glRotatef(90, 1, 0, 0); glScalef(1.0f, 0.6f, 1.0f);
    glutSolidTorus(0.4, 10.0, 8, 40); glPopMatrix();
    glTranslatef(0, 0, 6.0f);
    for (int i = -1; i <= 1; i += 2) {
        glPushMatrix(); glTranslatef(i * 0.8f, 0, 0);
        drawCylinderY(0.35f, 0.0f, 1.0f); glPopMatrix();
    }
    glPopMatrix();
}

// oxygen flow dots
void drawOxygenFlow()
{
    if (gO2Level < 0.01f) return;
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glColor4f(0.45f, 0.90f, 0.88f, 0.85f * gO2Level);
    for (int i = 0; i < 8; i++) {
        float t = gTime * 0.12f + i / 8.0f, p[3];
        t = t - (int)t;	// keep the decimal part, so each dot loops 0..1
        oxygenTubePoint(t, p);
        glPushMatrix(); glTranslatef(p[0], p[1], p[2]);
        glutSolidSphere(0.8, 10, 8); glPopMatrix();
    }
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

// writing panel: rail, screen, handwriting, text and reply
void drawPanelRail()
{
    float sl = panelSlide();
    if (sl < 0.05f) return;
    float y = BODY_TOP + panelRaise();
    setShine(0.6f, 80);
    setColor(0.62f, 0.63f, 0.65f);	// rail
    drawRoundedBox(-sl - 2.0f, y - 1.4f, PANEL_CZ - 2.2f, 4.0f, y - 0.2f, PANEL_CZ + 2.2f, 0.8f);
    glPushMatrix();	// swivel disc
    glTranslatef(-sl, 0, PANEL_CZ);
    setColor(0.76f, 0.66f, 0.50f);
    drawCylinderY(4.0f, y - 0.6f, y);
    glPopMatrix();
}

void drawWritingPanel()
{
    drawPanelRail();
    glPushMatrix();
    glTranslatef(-panelSlide(), BODY_TOP + panelRaise() + exPanel(), PANEL_CZ);
    glRotatef(panelYaw(), 0, 1, 0);	// turn the screen to the patient
    glTranslatef(0, 0, PANEL_LEN / 2);	// hinge line
    glRotatef(gPanelDeg, 1, 0, 0);	// lift the rear edge
    setShine(0.5f, 70);
    setColor(0.17f, 0.18f, 0.20f);	// tablet body
    drawRoundedBox(-PANEL_W / 2, 0, -PANEL_LEN, PANEL_W / 2, PANEL_THICK, 0, 2.0f);
    setColor(0.76f, 0.66f, 0.50f);	// edge line
    drawRoundedBox(-PANEL_W / 2 - 0.05f, PANEL_THICK * 0.45f, -PANEL_LEN - 0.05f,
                   PANEL_W / 2 + 0.05f, PANEL_THICK * 0.6f, 0.05f, 2.05f);
    setColor(0.62f, 0.63f, 0.65f);	// hinge barrel
    glPushMatrix(); glRotatef(90, 0, 0, 1);
    drawCylinderY(0.9f, -PANEL_W / 2 + 2, PANEL_W / 2 - 2); glPopMatrix();
    // support leg
    if (gPanelDeg > 1.0f) {
        setColor(0.20f, 0.21f, 0.23f);
        float a = gPanelDeg * PI / 180.0f;
        float h = (PANEL_LEN - 6) * sinf(a);	// height of the leg's upper end
        glPushMatrix();
        glTranslatef(0, 0, -(PANEL_LEN - 6));
        glRotatef(-gPanelDeg, 1, 0, 0);	// keep the leg vertical in the world
        drawBox(-4, -h, -0.6f, 4, 0, 0.6f);
        glPopMatrix();
    }

    float y = PANEL_THICK + 0.03f;
    if (!gShadowPass) {
        // screen
        glDisable(GL_LIGHTING);
        float s = gScreenOn;
        glColor3f(lerp(0.06f, 0.97f, s), lerp(0.07f, 0.96f, s), lerp(0.08f, 0.93f, s));
        glBegin(GL_QUADS);
        glVertex3f(-13, y, -23.5f); glVertex3f(13, y, -23.5f);
        glVertex3f(13, y, -1.5f); glVertex3f(-13, y, -1.5f);
        glEnd();

        glEnable(GL_BLEND);
        y += 0.05f;
        if (gScreenOn > 0.5f) {
            drawHandwriting(gWriteLen, y, gInkAlpha);
            // clean text
            float a = gCleanAlpha * (1.0f - gReplyAlpha);
            drawTexQuadXZ(gTexMsg, 0, -16.8f, 8.6f * gMsgAspect, 8.6f, y, a);
            glColor4f(0.22f, 0.22f, 0.24f, a);
            glPushMatrix(); glTranslatef(0, y, -9.0f); glRotatef(-90, 1, 0, 0);
            drawStrokeText("I miss you", 2.4f, 1.4f); glPopMatrix();
            // reply
            drawTexQuadXZ(gTexReply, 0, -16.8f, 25.0f, 25.0f / gReplyAspect, y, gReplyAlpha);
            glColor4f(0.25f, 0.33f, 0.45f, gReplyAlpha);
            glPushMatrix(); glTranslatef(0, y, -9.0f); glRotatef(-90, 1, 0, 0);
            drawStrokeText("I miss you too", 2.4f, 1.4f); glPopMatrix();
        }
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }

    glPopMatrix();
}

// column, arm and tray
void drawTray()
{
    // origin = tray centre
    Outline o;
    buildOutline(o, -TRAY_W / 2, -TRAY_D / 2, TRAY_W / 2, TRAY_D / 2, 3.0f);
    setShine(0.25f, 20);
    setColor(0.80f, 0.70f, 0.56f);	// top
    drawOutlineCap(o, TRAY_THICK, true);
    setColor(0.20f, 0.21f, 0.23f);
    drawOutlineSides(o, 0, TRAY_THICK + 1.4f);	// raised edge
    drawOutlineCap(o, 0, false);

    // medication cup
    glPushMatrix();
    glTranslatef(CUP_DX, TRAY_THICK, CUP_DZ);
    setColor(0.97f, 0.95f, 0.90f);
    glPushMatrix(); glRotatef(-90, 1, 0, 0);
    drawTube(CUP_R * 0.85f, CUP_R, CUP_H, 32);
    drawDiskZ(CUP_R * 0.85f, 32);
    glPopMatrix();
    setColor(0.76f, 0.66f, 0.50f);	// band
    glPushMatrix(); glTranslatef(0, CUP_H - 1.5f, 0); glRotatef(-90, 1, 0, 0);
    drawTube(CUP_R * 0.98f + 0.05f, CUP_R + 0.05f, 1.0f, 32); glPopMatrix();
    if (gPillInCup) {
        setColor(0.98f, 0.92f, 0.80f);
        glTranslatef(0.3f, 1.2f, 0.2f); glScalef(1.6f, 0.7f, 0.8f);
        glutSolidSphere(0.6, 12, 8);
    }
    glPopMatrix();

    // fingertip pulse oximeter
    glPushMatrix();
    glTranslatef(9.5f, TRAY_THICK, 6.0f);
    glRotatef(-20, 0, 1, 0);
    setShine(0.5f, 60);
    setColor(0.94f, 0.93f, 0.91f);
    drawRoundedBox(-3.4f, 0.0f, -1.9f, 3.4f, 1.5f, 1.9f, 0.9f);	// lower shell
    setColor(0.30f, 0.31f, 0.33f);
    drawRoundedBox(-3.0f, 1.5f, -1.4f, 2.8f, 2.1f, 1.4f, 0.6f);	// finger slot
    setColor(0.76f, 0.66f, 0.50f);
    glPushMatrix(); glTranslatef(3.3f, 1.8f, 0); glRotatef(90, 1, 0, 0);	// hinge pin
    drawCylinderY(0.45f, -1.6f, 1.6f); glPopMatrix();

    // upper shell opens about the hinge
    glPushMatrix();
    glTranslatef(3.3f, 1.8f, 0);
    glRotatef(-50.0f * gOxiOpen, 0, 0, 1);
    glTranslatef(-3.3f, -1.8f, 0);
    setColor(0.94f, 0.93f, 0.91f);
    drawRoundedBox(-3.2f, 2.1f, -1.8f, 3.4f, 3.5f, 1.8f, 0.9f);	// upper shell
    setColor(0.30f, 0.31f, 0.33f);
    drawRoundedBox(-2.8f, 1.95f, -1.3f, 2.6f, 2.15f, 1.3f, 0.5f);	// upper finger pad
    if (!gShadowPass) {
        glDisable(GL_LIGHTING);
        glColor3f(0.06f, 0.07f, 0.08f);	// display glass
        drawBox(-2.6f, 3.5f, -1.2f, 1.3f, 3.56f, 1.2f);
        glColor3f(0.45f, 0.90f, 0.85f);
        if (gOxiShow == 2) {	// reading
            glPushMatrix(); glTranslatef(-1.0f, 3.58f, 0.55f); glRotatef(-90, 1, 0, 0);
            drawStrokeText("98", 1.0f, 1.2f); glPopMatrix();
        }
        glEnable(GL_LIGHTING);
    }
    glPopMatrix();	// upper shell
    glPopMatrix();
}

// drinking glass (transparent pass)
void drawTrayGlass()
{
    float cx, cz;
    trayCentre(gArmDeg, &cx, &cz);
    glPushMatrix();
    glTranslatef(cx + 4.0f, trayBottomY() + exTray() + TRAY_THICK, cz - 3.0f);
    glDisable(GL_LIGHTING);
    glColor4f(0.62f, 0.76f, 0.84f, 0.40f);	// water
    drawCylinderY(3.05f, 0.85f, 7.6f);
    glColor4f(0.80f, 0.90f, 0.96f, 0.45f);	// water surface
    glPushMatrix(); glTranslatef(0, 7.6f, 0); glRotatef(-90, 1, 0, 0);
    drawDiskZ(3.05, 32); glPopMatrix();
    glEnable(GL_LIGHTING);
    setShine(1.0f, 110);
    glColor4f(0.90f, 0.95f, 0.98f, 0.20f);
    glPushMatrix(); glRotatef(-90, 1, 0, 0);
    drawTube(3.3, 3.5, 11.0, 40);	// slightly tapered wall
    glPopMatrix();
    glColor4f(0.90f, 0.95f, 0.98f, 0.45f);	// thick base
    drawCylinderY(3.3f, 0.05f, 0.75f);
    glColor4f(1.0f, 1.0f, 1.0f, 0.55f);	// rim
    glPushMatrix(); glTranslatef(0, 11.0f, 0); glRotatef(90, 1, 0, 0);
    glutSolidTorus(0.07, 3.5, 6, 40); glPopMatrix();
    setShine(0.3f, 30);
    glPopMatrix();
}

/*
 *  Hierarchy (parent -> child):
 *
 *   Column (translate to the pivot)
 *     Outer sleeve                     fixed
 *     Stage 1                          translate up lift1
 *       Stage 2                        translate up lift2
 *         Swing arm                    rotate R_y(theta)
 *           Tray                       translate ARM_LEN, then rotate R_y(-theta)
 *             Cups, oximeter, pill
 *
 *   M_tray = T_pivot * T_lift * R_y(theta) * T_arm * R_y(-theta)
 */
void drawColumnAndArm()
{
    float lift1 = gLift < STAGE1_TRAVEL ? gLift : STAGE1_TRAVEL;	// stage 1 moves first
    float lift2 = gLift - lift1;	// then stage 2

    glPushMatrix();
    glTranslatef(PIVOT_X, 0, PIVOT_Z);
    setShine(0.5f, 60);
    setColor(0.94f, 0.93f, 0.91f);
    drawCylinderY(R_SLEEVE, SLEEVE_Y0, SLEEVE_Y0 + SLEEVE_LEN);

    glPushMatrix();	// stage 1
    glTranslatef(0, lift1 + exStage1(), 0);
    setColor(0.78f, 0.80f, 0.82f);
    drawCylinderY(R_STAGE1, STAGE1_Y0, STAGE1_Y0 + STAGE1_LEN);
    setColor(0.76f, 0.66f, 0.50f);	// trim ring
    drawCylinderY(R_STAGE1 + 0.15f, STAGE1_Y0 + STAGE1_LEN - 0.8f, STAGE1_Y0 + STAGE1_LEN);

    glPushMatrix();	// stage 2
    glTranslatef(0, STAGE1_Y0 + STAGE2_OFF + lift2 + exStage2() - exStage1(), 0);
    setColor(0.70f, 0.72f, 0.75f);
    drawCylinderY(R_STAGE2, 0, STAGE2_LEN);
    glTranslatef(0, STAGE2_LEN + exArm() - exStage2(), 0);	// top of stage 2

    glPushMatrix();	// swing arm
    glRotatef(gArmDeg, 0, 1, 0);
    setColor(0.94f, 0.93f, 0.91f);
    drawCylinderY(HUB_R, 0, ARM_THICK);
    drawRoundedBox(0, 0.2f, -ARM_W / 2, ARM_LEN, ARM_THICK - 0.2f, ARM_W / 2, 1.2f);
    glTranslatef(ARM_LEN, exTray() - exArm(), 0);	// arm end
    glRotatef(-gArmDeg, 0, 1, 0);	// cancel the arm rotation
    setColor(0.70f, 0.72f, 0.75f);
    drawCylinderY(1.6f, 0, ARM_THICK + POST_H);
    glTranslatef(0, ARM_THICK + POST_H, 0);
    drawTray();
    glPopMatrix();	// arm

    glPopMatrix();	// stage 2
    glPopMatrix();	// stage 1
    glPopMatrix();	// column
}

void drawMovingPill()
{
    if (!gPillMoving || gShadowPass) return;
    glPushMatrix();
    glTranslatef(gPillPos[0], gPillPos[1], gPillPos[2]);
    glScalef(1.6f, 0.7f, 0.8f);
    setColor(0.98f, 0.60f, 0.20f);	// orange so it is easy to follow
    glutSolidSphere(0.6, 12, 8);
    glPopMatrix();
}

void drawDeviceOpaque()
{
    drawColumnMount();
    drawOxygenModule();
    drawMedicationChamber();
    drawChuteFrame();
    drawWritingPanel();
    drawColumnAndArm();
    drawMovingPill();
}

// message particle path (cubic Bezier)
void particlePoint(float t, float out[3])
{
    float A[3] = { -39.7f, 71.9f, 6.5f };	// centre of the panel screen at the bedside
    float B[3] = { 95.0f, 118.0f, WALL_Z + 4.0f };	// upper right, towards the family
    if (!gParticleBack) {
        float C1[3] = { A[0] - 10, A[1] + 55, A[2] + 30 }, C2[3] = { B[0] - 40, B[1] + 45, B[2] + 40 };
        bezier3(A, C1, C2, B, t, out);
    } else {
        float D1[3] = { B[0] - 20, B[1] + 10, B[2] + 70 }, D2[3] = { A[0] + 40, A[1] + 40, A[2] + 20 };
        bezier3(B, D1, D2, A, t, out);
    }
}

// health data particle path
void syncPoint(float t, float out[3])
{
    float cx, cz; trayCentre(gArmDeg, &cx, &cz);
    float A[3] = { cx + 9.5f, trayBottomY() + TRAY_THICK + 4.0f, cz + 6.0f };
    float B[3] = { 95.0f, 118.0f, WALL_Z + 4.0f };
    float C1[3] = { A[0], A[1] + 45, A[2] + 25 }, C2[3] = { B[0] - 35, B[1] + 40, B[2] + 45 };
    bezier3(A, C1, C2, B, t, out);
}

// glowing particle with a short trail (health data, message or reply)
void drawParticle()
{
    float t, r, g, b;
    if (gSyncT >= 0) { t = gSyncT; r = 0.45f; g = 0.92f; b = 0.86f; }	// health data: cyan
    else if (gParticleT >= 0) {
        t = gParticleT;
        if (gParticleBack) { r = 0.45f; g = 0.70f; b = 1.0f; }	// reply: blue
        else { r = 1.0f; g = 0.78f; b = 0.45f; }	// message: warm
    }
    else return;
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    for (int i = 0; i < 6; i++) {	// i = 0 is the particle, then the trail
        float ti = t - i * 0.025f, p[3];
        if (ti < 0) break;
        if (gSyncT >= 0) syncPoint(ti, p); else particlePoint(ti, p);
        float k = 1.0f - i / 6.0f;	// smaller and fainter
        glColor4f(r, g, b, 0.9f * k);
        glPushMatrix(); glTranslatef(p[0], p[1], p[2]);
        glutSolidSphere(2.4f * k, 16, 12);
        glPopMatrix();
    }
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

// exploded view labels
void drawLabel(float x, float y, float z, const char* text)
{
    glRasterPos3f(x, y, z);
    for (; *text; text++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *text);
}

void drawExplodeLabels()
{
    if (gExplode < 0.6f) return;
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glColor3f(0.16f, 0.16f, 0.18f);
    drawLabel(-70, 22, 24, "Oxygen concept module");
    drawLabel(-82, 50 + exMid(), 24, "Medication chamber + turntable");
    drawLabel(-62, 64 + exPanel(), 10, "Foldable writing panel");
    drawLabel(40, 26 + exStage1(), -29, "Telescopic stage 1");
    drawLabel(40, 40 + exStage2(), -29, "Telescopic stage 2");
    drawLabel(40, 52 + exArm(), -29, "Rotating joint");
    drawLabel(20, 62 + exTray(), 40, "Tray: cups + oximeter");
    drawLabel(40, 6, -36, "Plinth + column spine");
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

// ===== 9. Lighting and shadows =====
GLfloat gShadowLight[4] = { 60, 400, 260, 1 };	// high above the room

void setupLights()
{
    GLfloat amb[] = { 0.30f, 0.30f, 0.31f, 1 };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);

    // LIGHT0: daylight (directional)
    GLfloat p0[] = { 0.35f, 1.0f, 0.55f, 0.0f };
    GLfloat d0[] = { 0.82f, 0.77f, 0.68f, 1 };
    GLfloat s0[] = { 0.6f, 0.58f, 0.54f, 1 };
    glLightfv(GL_LIGHT0, GL_POSITION, p0);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, d0);
    glLightfv(GL_LIGHT0, GL_SPECULAR, s0);

    // LIGHT1: fill light
    GLfloat p1[] = { -1.0f, 0.4f, 0.5f, 0.0f };
    GLfloat d1[] = { 0.16f, 0.18f, 0.22f, 1 };
    GLfloat s1[] = { 0, 0, 0, 1 };
    glLightfv(GL_LIGHT1, GL_POSITION, p1);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, d1);
    glLightfv(GL_LIGHT1, GL_SPECULAR, s1);
}

// shadow matrix (Lab 8 / Shadow Toy)
void shadowMatrix(GLfloat m[16], const GLfloat plane[4], const GLfloat light[4])
{
    GLfloat dot = plane[0] * light[0] + plane[1] * light[1] + plane[2] * light[2] + plane[3] * light[3];
    for (int c = 0; c < 4; c++)
        for (int r = 0; r < 4; r++)
            m[c * 4 + r] = (r == c ? dot : 0.0f) - light[r] * plane[c];
}

// planar shadow + stencil: each floor pixel is darkened only once
// Reference [8]: Kilgard, stencil buffer shadows; [9]: glStencilFunc / glStencilOp
void drawShadows()
{
    GLfloat plane[4] = { 0, 1, 0, -0.05f };	// just above the floor
    GLfloat m[16];
    shadowMatrix(m, plane, gShadowLight);

    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_EQUAL, 1, 0xFF);	// only on the floor ...
    glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);	// ... and only once per pixel
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -1.0f);
    glColor4f(0.10f, 0.09f, 0.08f, 0.24f);

    gShadowPass = true;
    glPushMatrix();
    glMultMatrixf(m);
    drawDeviceOpaque();
    drawBed();
    glPopMatrix();
    gShadowPass = false;

    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glDisable(GL_STENCIL_TEST);
}

// ===== 10. Family phone (second viewport) =====
void drawBubble(float x0, float y0, float x1, float y1, float z)
{
    Outline o;
    buildOutline(o, x0, y0, x1, y1, 0.35f);	// reuse the rounded outline in X-Y
    glBegin(GL_POLYGON);
    for (int i = 0; i < o.n; i++) glVertex3f(o.x[i], o.z[i], z);
    glEnd();
}

void drawPhoneViewport()
{
    if (gPhoneSlide < 0.01f) return;
    int pw = (int)(gWinW * 0.20f), ph = (int)(pw * 1.75f);
    int px = gWinW - pw - 24 + (int)((1.0f - gPhoneSlide) * (pw + 40));
    int py = 70;

    glViewport(px, py, pw, ph);
    // background of the small viewport
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    gluOrtho2D(0, 1, 0, 1);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST);
    glColor3f(0.11f, 0.12f, 0.14f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(1, 0); glVertex2f(1, 1); glVertex2f(0, 1);
    glEnd();
    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glClear(GL_DEPTH_BUFFER_BIT);	// the main scene is finished

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluPerspective(30, (float)pw / ph, 1, 100);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    GLfloat lp[] = { 0.3f, 0.6f, 1.0f, 0.0f };	// light fixed to the camera
    GLfloat ld[] = { 0.8f, 0.8f, 0.8f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lp);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, ld);
    gluLookAt(0, 0, 32, 0, 0, 0, 0, 1, 0);

    // phone body
    setShine(0.7f, 80);
    setColor(0.20f, 0.22f, 0.26f);
    glPushMatrix(); glRotatef(90, 1, 0, 0);
    drawRoundedBox(-3.8f, -0.4f, -7.4f, 3.8f, 0.4f, 7.4f, 0.9f);
    glPopMatrix();

    glDisable(GL_LIGHTING);
    float z = 0.42f;
    glColor3f(0.98f, 0.97f, 0.95f);	// screen
    drawBubble(-3.4f, -6.9f, 3.4f, 6.9f, z);
    z += 0.01f;
    glColor3f(0.20f, 0.21f, 0.23f);	// header bar
    drawBubble(-3.4f, 5.4f, 3.4f, 6.9f, z);
    glColor3f(0.90f, 0.82f, 0.68f);
    glPushMatrix(); glTranslatef(0, 5.9f, z + 0.01f);
    drawStrokeText("Family Chat", 0.55f, 1.2f); glPopMatrix();

    glEnable(GL_BLEND);
    if (gPhoneStage == 0 && (gPhoneHealth || gSyncT >= 0)) {	// health update card
        glColor3f(0.88f, 0.95f, 0.94f);
        drawBubble(-3.1f, -1.4f, 3.1f, 4.7f, z);
        glColor3f(0.20f, 0.45f, 0.44f);
        glPushMatrix(); glTranslatef(0, 3.75f, z + 0.01f);
        drawStrokeText("Health update", 0.5f, 1.2f); glPopMatrix();
        glColor3f(0.30f, 0.30f, 0.32f);
        glPushMatrix(); glTranslatef(0, 2.85f, z + 0.01f);
        drawStrokeText("Medicine delivered  14:02", 0.32f, 1.0f); glPopMatrix();
        if (gPhoneHealth) {
            glColor3f(0.15f, 0.35f, 0.35f);
            glPushMatrix(); glTranslatef(0, 1.5f, z + 0.01f);
            drawStrokeText("SpO2  98 %", 0.62f, 1.5f); glPopMatrix();
            glPushMatrix(); glTranslatef(0, 0.35f, z + 0.01f);
            drawStrokeText("Pulse  72 bpm", 0.55f, 1.3f); glPopMatrix();
        }
        glColor3f(0.50f, 0.50f, 0.50f);
        glPushMatrix(); glTranslatef(0, -0.8f, z + 0.01f);
        drawStrokeText("simulated data - not a diagnosis", 0.24f, 1.0f); glPopMatrix();
    }
    if (gPhoneStage >= 1) {	// received message (left)
        glColor3f(0.92f, 0.91f, 0.89f);
        drawBubble(-3.1f, 1.4f, 1.6f, 4.6f, z);
        drawTexQuadXY(gTexMsg, -0.75f, 3.55f, 1.3f * gMsgAspect, 1.3f, z + 0.01f, 1);
        glColor3f(0.22f, 0.22f, 0.24f);
        glPushMatrix(); glTranslatef(-0.75f, 1.9f, z + 0.01f);
        drawStrokeText("I miss you", 0.5f, 1.2f); glPopMatrix();
    }
    if (gPhoneStage >= 2) {	// reply (right)
        glColor3f(0.84f, 0.89f, 0.95f);
        drawBubble(-1.9f, -2.4f, 3.1f, 0.8f, z);
        drawTexQuadXY(gTexReply, 0.6f, -0.15f, 5.2f, 5.2f / gReplyAspect, z + 0.01f, 1);
        glColor3f(0.25f, 0.33f, 0.45f);
        glPushMatrix(); glTranslatef(0.6f, -1.7f, z + 0.01f);
        drawStrokeText("I miss you too", 0.48f, 1.1f); glPopMatrix();
    }
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();

    // label under the phone
    glViewport(0, 0, gWinW, gWinH);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); gluOrtho2D(0, gWinW, 0, gWinH);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glDisable(GL_LIGHTING);
    glColor3f(0.92f, 0.90f, 0.86f);
    drawBitmapText((float)px + 12, (float)py + 10, "Family phone  (simulated)", GLUT_BITMAP_HELVETICA_10);
    glEnable(GL_LIGHTING);
    glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW);
}

// ===== 11. 2D overlay =====
void panel2D(float x0, float y0, float x1, float y1, float r, float g, float b, float a)
{
    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);
    glVertex2f(x0, y0); glVertex2f(x1, y0); glVertex2f(x1, y1); glVertex2f(x0, y1);
    glEnd();
}

float bitmapWidth(const char* s, void* font)
{
    float w = 0;
    for (; *s; s++) w += glutBitmapWidth(font, *s);
    return w;
}

void drawOverlay()
{
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); gluOrtho2D(0, gWinW, 0, gWinH);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();

    const char* views[6] = { "", "FRONT VIEW", "SIDE VIEW", "TOP VIEW", "PERSPECTIVE", "EXPLODED VIEW" };
    float W = (float)gWinW, H = (float)gWinH;

    float tc = 0.18f;

    // product title
    glColor3f(tc, tc, tc);
    drawBitmapText(28, H - 36, "WITHIN REACH", GLUT_BITMAP_HELVETICA_18);
    drawBitmapText(W - 28 - bitmapWidth(views[gView], GLUT_BITMAP_HELVETICA_10), H - 34, views[gView], GLUT_BITMAP_HELVETICA_10);

    // caption
    if (gMessage[0]) {
        float w = bitmapWidth(gMessage, GLUT_BITMAP_HELVETICA_18);
        float y = 60;
        panel2D(W / 2 - w / 2 - 22, y - 12, W / 2 + w / 2 + 22, y + 26, 0.06f, 0.06f, 0.07f, 0.62f);
        glColor3f(0.97f, 0.96f, 0.94f);
        drawBitmapText(W / 2 - w / 2, y, gMessage, GLUT_BITMAP_HELVETICA_18);
    }

    // slogan
    if (gSloganAlpha > 0.01f) {
        float a = gSloganAlpha, cy = H * 0.27f;
        panel2D(0, cy - 70, W, cy + 70, 0.05f, 0.05f, 0.06f, 0.70f * a);
        glColor4f(0.97f, 0.96f, 0.94f, a);
        glPushMatrix(); glTranslatef(W / 2, cy - 12, 0);
        drawStrokeText("Care Within Reach. Love Beyond Distance.", 26, 1.6f); glPopMatrix();
    }

    // controls
    const char* keys = "SPACE demo   O oxygen   M medication   W write message   P panel   "
                       "1-5 views   arrows camera   +/- zoom   R reset   ESC quit";
    glColor3f(tc * 0.9f, tc * 0.9f, tc * 0.9f);
    drawBitmapText(W / 2 - bitmapWidth(keys, GLUT_BITMAP_HELVETICA_10) / 2, 12,
                   keys, GLUT_BITMAP_HELVETICA_10);

    glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

// ===== 12. Camera, display, input =====
void setCamera()
{
    float aspect = (float)gWinW / gWinH;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    if (gView >= 4) gluPerspective(38.0, aspect, 5.0, 3000.0);
    else { float h = gOrthoHalf, w = h * aspect; glOrtho(-w, w, -h, h, -1000.0, 1000.0); }
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    float lx = -12.0f + gPanX, ly = 58.0f + gPanY, lz = 5.0f;
    switch (gView) {
    case 1: gluLookAt(lx, ly, 500, lx, ly, 0, 0, 1, 0); break;	// front
    case 2: gluLookAt(500, ly, -gPanX, 0, ly, -gPanX, 0, 1, 0); break;	// right side
    case 3: gluLookAt(lx, 500, 10 - gPanY, lx, 0, 10 - gPanY, 0, 0, -1); break;	// top
    default: {
        float yaw = gYaw * PI / 180.0f, pitch = gPitch * PI / 180.0f, dist = gDist;
        if (gView == 5) { lx = 10; ly = 60; lz = 5; dist = gDist * 0.72f; }
        gluLookAt(lx + dist * cosf(pitch) * sinf(yaw), ly + dist * sinf(pitch),
        lz + dist * cosf(pitch) * cosf(yaw), lx, ly, lz, 0, 1, 0);
    }
    }
}

void display()
{
    glViewport(0, 0, gWinW, gWinH);
    glClearColor(0.80f, 0.77f, 0.72f, 1);
    glClearStencil(0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    setCamera();
    setupLights();

    // 1. floor, marked with 1 in the stencil buffer
    // Reference [8], [9]
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    setShine(0.15f, 10);
    drawFloor();
    glDisable(GL_STENCIL_TEST);

    // 2. shadows on the floor
    drawShadows();

    // 3. opaque objects
    drawWalls();
    drawBed();
    drawOxygenTube();
    drawDeviceOpaque();

    // 4. transparent objects last
    glEnable(GL_BLEND);
    drawTransparentHousingParts();
    drawTrayGlass();
    glDisable(GL_BLEND);
    drawOxygenFlow();
    drawParticle();
    drawExplodeLabels();

    // 5. phone viewport, then the 2D overlay
    drawPhoneViewport();
    glViewport(0, 0, gWinW, gWinH);
    drawOverlay();
    glutSwapBuffers();
}

void reshape(int w, int h)
{
    gWinW = w;
    gWinH = h > 0 ? h : 1;
    glViewport(0, 0, gWinW, gWinH);
}

void resetScene()
{
    gLift = 0; gArmDeg = DOCK_DEG; gTurnDeg = DOOR_ANG; gDoorDeg = 0;
    gPanelDeg = gPanelTarget = 0; gPanelOut = 0;
    gO2 = false; gO2Level = 0; gOxiOpen = 0; gOxiShow = 0; gSyncT = -1; gPhoneHealth = false; gDemoT = 0;
    gPillInCup = false; gPillMoving = false;
    gScreenOn = 0; gWriteLen = 0; gInkAlpha = 1; gCleanAlpha = 0; gReplyAlpha = 0;
    gPhoneSlide = 0; gPhoneStage = 0; gParticleT = -1; gSloganAlpha = 0;
    gMech = M_STANDBY; gCom = C_IDLE; gDemo = 0;
    gMessage[0] = '\0';
    gExplode = gExplodeTarget = 0;
    gView = 4; gYaw = 30; gPitch = 24; gDist = 210; gOrthoHalf = 85; gPanX = gPanY = 0;
}

void keyboard(unsigned char key, int x, int y)
{
    switch (key) {
    case ' ': if (gMech == M_STANDBY && gCom == C_IDLE && gDemo == 0) startOxygenIntro(); break;
    case 'o': case 'O': gO2 = !gO2; break;
    case 'm': case 'M': startMedication(); break;
    case 'w': case 'W': startMessage(); break;
    case 'p': case 'P':
        if (gCom != C_IDLE) break;
        if (mechDocked()) { gPanelTarget = (gPanelTarget > 0) ? 0.0f : PANEL_OPEN_DEG; gMessage[0] = '\0'; }
        else strcpy(gMessage, "Panel locked: arm is moving");
        break;
    case '1': case '2': case '3': case '4':
        gView = key - '0'; gPanX = gPanY = 0; gExplodeTarget = 0; break;
    case '5':
        if (mechDocked() && gCom == C_IDLE && gPanelOut == 0.0f) { gView = 5; gExplodeTarget = 1; gPanelTarget = 0; }
        break;
    case '+': case '=': if (gView >= 4) gDist *= 0.9f; else gOrthoHalf *= 0.9f; break;
    case '-': case '_': if (gView >= 4) gDist *= 1.1f; else gOrthoHalf *= 1.1f; break;
    case 'r': case 'R': resetScene(); break;
    case 27: exit(0);
    }
}

void special(int key, int x, int y)
{
    if (gView >= 4) {
        if (key == GLUT_KEY_LEFT) gYaw -= 5;
        if (key == GLUT_KEY_RIGHT) gYaw += 5;
        if (key == GLUT_KEY_UP) { gPitch += 4; if (gPitch > 80) gPitch = 80; }
        if (key == GLUT_KEY_DOWN) { gPitch -= 4; if (gPitch < 2) gPitch = 2; }
    } else {
        float step = gOrthoHalf * 0.1f;
        if (key == GLUT_KEY_LEFT) gPanX -= step;
        if (key == GLUT_KEY_RIGHT) gPanX += step;
        if (key == GLUT_KEY_UP) gPanY += step;
        if (key == GLUT_KEY_DOWN) gPanY -= step;
    }
}

void init()
{
    // arm length and angles from the reference positions
    float dx = DOCK_X - PIVOT_X, dz = DOCK_Z - PIVOT_Z;
    ARM_LEN = sqrtf(dx * dx + dz * dz);
    DOCK_DEG = atan2f(-dz, dx) * 180.0f / PI;
    DELIVER_DEG = atan2f(-(DELIVER_Z - PIVOT_Z), DELIVER_X - PIVOT_X) * 180.0f / PI;
    DOOR_ANG = atan2f(BODY_HALF_D - TT_CZ, DOOR_X - TT_CX) * 180.0f / PI;	// turntable -> door

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);	// glScalef changes normal lengths
    glShadeModel(GL_SMOOTH);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_COLOR_MATERIAL);

    gTexWood = loadFloorTexture("assets/wood_floor.jpg");
    gTexMsg = loadPNG("assets/msg_cn.png", &gMsgAspect);
    gTexReply = loadPNG("assets/reply_cn.png", &gReplyAspect);
    buildHandwriting();
    resetScene();
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_STENCIL);
    glutInitWindowSize(gWinW, gWinH);
    glutInitWindowPosition(40, 30);
    glutCreateWindow("Within Reach - Care Within Reach. Love Beyond Distance.");
    init();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
    gLastMs = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, timer, 0);
    glutMainLoop();
    return 0;
}
