#include <libdragon.h>
#include <GL/gl.h>
#include <GL/gl_integration.h>
#include <GL/glu.h>
#include <math.h>
#include <stdint.h>
#include <stdbool.h>

#define PI 3.14159265358979323846f
#define WORLD_LIMIT 18.0f

typedef struct { float x,y,z; } V3;
typedef struct { float x,y,z; } Vertex;
typedef struct {
    const Vertex *v;
    const uint16_t *idx;
    uint16_t count;
} Mesh;

static V3 player = {0.0f,0.0f,4.0f};
static float player_yaw = 0.0f;
static float camera_yaw = 0.0f;
static float camera_distance = 8.5f;

/* Faceted evergreen mesh: tapered trunk and three angular crown tiers.
   One shared mesh is instanced throughout the level. */
static const Vertex tree_v[] = {
 {-0.16f,0,-0.14f},{0.16f,0,-0.14f},{0.12f,1.25f,-0.10f},{-0.12f,1.25f,-0.10f},
 {-0.14f,0,0.14f},{0.14f,0,0.14f},{0.10f,1.25f,0.12f},{-0.10f,1.25f,0.12f},
 {-0.88f,1.10f,-0.72f},{0.82f,1.10f,-0.70f},{0.80f,1.10f,0.78f},{-0.82f,1.10f,0.76f},{0,3.55f,0},
 {-0.62f,1.95f,-0.52f},{0.60f,1.95f,-0.50f},{0.58f,1.95f,0.60f},{-0.60f,1.95f,0.58f},{0,3.85f,0},
 {-0.38f,2.65f,-0.32f},{0.38f,2.65f,-0.30f},{0.36f,2.65f,0.38f},{-0.38f,2.65f,0.36f},{0,4.05f,0}
};
static const uint16_t tree_i[] = {
 0,1,2,0,2,3,4,6,5,4,7,6,
 8,9,12,9,10,12,10,11,12,11,8,12,
 8,9,13,9,14,13,9,10,14,10,15,14,10,11,15,11,16,15,11,8,16,8,13,16,
 13,14,17,14,15,17,15,16,17,16,13,17,
 13,14,18,14,19,18,14,15,19,15,20,19,15,16,20,16,21,20,16,13,21,13,18,21,
 18,19,22,19,20,22,20,21,22,21,18,22
};
static const Mesh TREE_TRUNK = {tree_v,tree_i,12};
static const Mesh TREE_CROWN = {tree_v,tree_i+12,(sizeof(tree_i)/sizeof(tree_i[0]))-12};

/* Tapered cottage walls with a pitched roof silhouette. */
static const Vertex house_v[] = {
 {-1.25f,0,-1.0f},{1.25f,0,-1.0f},{1.12f,1.55f,-0.9f},{-1.12f,1.55f,-0.9f},
 {-1.25f,0,1.0f},{1.25f,0,1.0f},{1.12f,1.55f,0.9f},{-1.12f,1.55f,0.9f},
 {0,2.45f,-1.0f},{0,2.45f,1.0f}
};
static const uint16_t house_i[] = {
 0,1,2,0,2,3,4,6,5,4,7,6,0,4,5,0,5,1,1,5,6,1,6,2,
 4,0,3,4,3,7,3,2,8,3,8,7,7,8,9,7,9,6,6,9,2,2,9,8
};
static const Mesh HOUSE = {house_v,house_i,sizeof(house_i)/sizeof(house_i[0])};

/* Hero silhouette: tapered coat and faceted head. */
static const Vertex coat_v[] = {
 {-0.32f,.25f,-.20f},{.32f,.25f,-.20f},{.25f,1.12f,-.16f},{-.25f,1.12f,-.16f},
 {-.32f,.25f,.20f},{.32f,.25f,.20f},{.25f,1.12f,.16f},{-.25f,1.12f,.16f},
 {0,1.42f,0}
};
static const uint16_t coat_i[] = {
 0,1,2,0,2,3,4,6,5,4,7,6,0,4,5,0,5,1,1,5,6,1,6,2,
 4,0,3,4,3,7,3,2,8,2,1,8,1,0,8,7,3,8,6,7,8,2,6,8
};
static const Mesh COAT = {coat_v,coat_i,sizeof(coat_i)/sizeof(coat_i[0])};

static const Vertex head_v[] = {
 {0,0,-.25f},{.23f,.10f,-.17f},{.20f,.38f,-.15f},{0,.48f,-.16f},
 {-.20f,.38f,-.15f},{-.23f,.10f,-.17f},{0,.14f,.23f}
};
static const uint16_t head_i[] = {
 0,1,2,0,2,3,0,3,4,0,4,5,1,6,2,2,6,3,3,6,4,4,6,5,5,6,1
};
static const Mesh HEAD = {head_v,head_i,sizeof(head_i)/sizeof(head_i[0])};

static const Vertex floor_v[] = {
 {-22,0,-22},{22,0,-22},{22,0,22},{-22,0,22}
};
static const uint16_t floor_i[] = {0,2,1,0,3,2};
static const Mesh FLOOR = {floor_v,floor_i,6};

static void mesh_draw(const Mesh *m) {
    glBegin(GL_TRIANGLES);
    for (uint16_t i=0;i<m->count;i++) {
        const Vertex *v=&m->v[m->idx[i]];
        glVertex3f(v->x,v->y,v->z);
    }
    glEnd();
}

static void tree_draw(float x,float z,float s) {
    glPushMatrix(); glTranslatef(x,0,z); glScalef(s,s,s);
    glColor3f(.28f,.17f,.11f); mesh_draw(&TREE_TRUNK);
    glColor3f(.12f,.29f,.20f); mesh_draw(&TREE_CROWN);
    glPopMatrix();
}

static void house_draw(float x,float z,float yaw,float tint) {
    glPushMatrix(); glTranslatef(x,0,z); glRotatef(yaw,0,1,0);
    glColor3f(.48f*tint,.34f*tint,.25f*tint); mesh_draw(&HOUSE);
    glColor3f(.31f,.14f,.12f);
    glBegin(GL_TRIANGLES);
      glVertex3f(-1.4f,1.5f,-1.08f); glVertex3f(0,2.72f,-1.08f); glVertex3f(1.4f,1.5f,-1.08f);
      glVertex3f(-1.4f,1.5f,1.08f); glVertex3f(1.4f,1.5f,1.08f); glVertex3f(0,2.72f,1.08f);
      glVertex3f(-1.4f,1.5f,-1.08f); glVertex3f(-1.4f,1.5f,1.08f); glVertex3f(0,2.72f,1.08f);
      glVertex3f(1.4f,1.5f,-1.08f); glVertex3f(0,2.72f,1.08f); glVertex3f(1.4f,1.5f,1.08f);
    glEnd();
    glColor3f(.16f,.10f,.09f);
    glBegin(GL_TRIANGLES);
      glVertex3f(-.22f,0,-1.01f); glVertex3f(.22f,0,-1.01f); glVertex3f(.19f,.95f,-.95f);
      glVertex3f(-.22f,0,-1.01f); glVertex3f(.19f,.95f,-.95f); glVertex3f(-.19f,.95f,-.95f);
    glEnd();
    glPopMatrix();
}

static void beacon_draw(void) {
    glPushMatrix(); glTranslatef(-8,0,-10);
    glColor3f(.31f,.30f,.35f);
    glBegin(GL_TRIANGLES);
      glVertex3f(-.9f,0,-.7f); glVertex3f(.9f,0,-.7f); glVertex3f(.65f,5,-.5f);
      glVertex3f(.9f,0,-.7f); glVertex3f(.7f,0,.7f); glVertex3f(.65f,5,-.5f);
      glVertex3f(.7f,0,.7f); glVertex3f(-.7f,0,.7f); glVertex3f(.65f,5,-.5f);
      glVertex3f(-.7f,0,.7f); glVertex3f(-.9f,0,-.7f); glVertex3f(.65f,5,-.5f);
    glEnd();
    glColor3f(.34f,.23f,.18f);
    glBegin(GL_TRIANGLES);
      glVertex3f(-1,4.8f,-.8f); glVertex3f(1,4.8f,-.8f); glVertex3f(0,5.9f,0);
      glVertex3f(1,4.8f,-.8f); glVertex3f(.8f,4.8f,.8f); glVertex3f(0,5.9f,0);
      glVertex3f(.8f,4.8f,.8f); glVertex3f(-.8f,4.8f,.8f); glVertex3f(0,5.9f,0);
      glVertex3f(-.8f,4.8f,.8f); glVertex3f(-1,4.8f,-.8f); glVertex3f(0,5.9f,0);
    glEnd();
    glColor3f(.08f,.10f,.15f);
    glBegin(GL_TRIANGLES);
      glVertex3f(-.2f,3.8f,-.58f); glVertex3f(.2f,3.8f,-.58f); glVertex3f(0,4.4f,-.56f);
    glEnd();
    glPopMatrix();
}

static void player_draw(void) {
    glPushMatrix(); glTranslatef(player.x,0,player.z); glRotatef(player_yaw,0,1,0);
    glColor3f(.18f,.12f,.11f);
    glBegin(GL_TRIANGLES);
      glVertex3f(-.27f,.02f,-.16f); glVertex3f(-.02f,.02f,-.16f); glVertex3f(-.04f,.3f,.1f);
      glVertex3f(.02f,.02f,-.16f); glVertex3f(.27f,.02f,-.16f); glVertex3f(.04f,.3f,.1f);
    glEnd();
    glColor3f(.56f,.28f,.18f); mesh_draw(&COAT);
    glColor3f(.78f,.48f,.16f);
    glBegin(GL_TRIANGLES);
      glVertex3f(-.28f,1.08f,-.18f); glVertex3f(.28f,1.08f,-.18f); glVertex3f(.15f,.98f,.22f);
      glVertex3f(-.28f,1.08f,-.18f); glVertex3f(.15f,.98f,.22f); glVertex3f(-.15f,.98f,.22f);
    glEnd();
    glColor3f(.78f,.61f,.43f); glPushMatrix(); glTranslatef(0,1.18f,-.02f); mesh_draw(&HEAD); glPopMatrix();
    glPopMatrix();
}

static void world_draw(void) {
    glColor3f(.20f,.31f,.22f); mesh_draw(&FLOOR);
    beacon_draw();
    house_draw(5.2f,-4.5f,-12,1.0f);
    house_draw(9,1,14,.9f);
    house_draw(-3.7f,-5.5f,4,.82f);
    tree_draw(-13,-13,1.2f); tree_draw(-9,-15,.9f); tree_draw(-3,-15,1.1f);
    tree_draw(4,-15,1.15f); tree_draw(12,-12,1.3f); tree_draw(15,-5,.95f);
    tree_draw(14,7,1.2f); tree_draw(-14,5,1.15f); tree_draw(-13,13,.9f);
    tree_draw(10,14,1.1f);
    player_draw();
}

static void update_game(void) {
    joypad_inputs_t in=joypad_get_inputs(JOYPAD_PORT_1);
    float sx=(float)in.stick_x/128.0f, sy=(float)in.stick_y/128.0f;
    if (fabsf(sx)<.12f) sx=0;
    if (fabsf(sy)<.12f) sy=0;
    float fx=sinf(camera_yaw), fz=-cosf(camera_yaw);
    float rx=cosf(camera_yaw), rz=sinf(camera_yaw);
    float dx=(rx*sx+fx*sy)*.11f, dz=(rz*sx+fz*sy)*.11f;
    player.x+=dx; player.z+=dz;
    if (sx!=0 || sy!=0) player_yaw=atan2f(dx,dz)*(180.0f/PI);
    if (player.x < -WORLD_LIMIT) player.x=-WORLD_LIMIT;
    if (player.x > WORLD_LIMIT) player.x=WORLD_LIMIT;
    if (player.z < -WORLD_LIMIT) player.z=-WORLD_LIMIT;
    if (player.z > WORLD_LIMIT) player.z=WORLD_LIMIT;
    joypad_buttons_t b=joypad_get_buttons_held(JOYPAD_PORT_1);
    if (b.c_left) camera_yaw-=.028f;
    if (b.c_right) camera_yaw+=.028f;
    if (b.c_up && camera_distance>5) camera_distance-=.06f;
    if (b.c_down && camera_distance<12) camera_distance+=.06f;
}

static void render_frame(void) {
    surface_t *fb=display_get(), *zbuf=display_get_zbuf();
    rdpq_attach(fb,zbuf);
    gl_context_begin();
    glClearColor(.10f,.14f,.20f,1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    float aspect=(float)display_get_width()/display_get_height();
    glFrustum(-.85f*aspect,.85f*aspect,-.85f,.85f,1,45);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    float cx=player.x-sinf(camera_yaw)*camera_distance;
    float cz=player.z+cosf(camera_yaw)*camera_distance;
    float cy=3.6f+camera_distance*.24f;
    gluLookAt(cx,cy,cz,player.x,1,player.z,0,1,0);
    glEnable(GL_DEPTH_TEST); glEnable(GL_CULL_FACE); glCullFace(GL_BACK);
    glDisable(GL_LIGHTING); glShadeModel(GL_FLAT);
    glEnable(GL_FOG); glFogf(GL_FOG_MODE,GL_LINEAR);
    glFogf(GL_FOG_START,15); glFogf(GL_FOG_END,31);
    const GLfloat fog[4]={.10f,.14f,.20f,1}; glFogfv(GL_FOG_COLOR,fog);
    world_draw();
    glDisable(GL_FOG);
    gl_context_end();
    rdpq_detach_show();
}

int main(void) {
    debug_init_emulog(); debug_init_usblog();
    display_init(RESOLUTION_320x240,DEPTH_16_BPP,3,GAMMA_NONE,FILTERS_RESAMPLE);
    rdpq_init(); gl_init(); joypad_init();
    debugf("BRACKENMERE: low-poly 3D village prototype ready\n");
    while (true) { joypad_poll(); update_game(); render_frame(); }
    return 0;
}
