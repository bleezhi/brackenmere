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

/* Core adventure state. The first release is intentionally self-contained:
   no heap allocation, tiny fixed entity arrays, and deterministic updates. */
typedef enum { MODE_TITLE, MODE_PLAY, MODE_DIALOGUE, MODE_PAUSE, MODE_ENDING } GameMode;
static GameMode game_mode = MODE_TITLE;
static unsigned lantern_count = 0;
static unsigned health = 3;
static unsigned dialogue_page = 0;
static unsigned message_timer = 0;
static bool lantern_found[5] = {false,false,false,false,false};
static bool met_elder = false;
static bool beacon_restored = false;
static const V3 lantern_spots[5] = {
    {-12.0f,0,-7.0f}, {11.0f,0,-9.0f}, {13.0f,0,10.0f},
    {-11.0f,0,12.0f}, {1.0f,0,-15.0f}
};
static const char *lantern_names[5] = {
    "Mossbell", "The Sunken Mill", "Candlefen", "Hollow Root", "Old Bracken"
};
static V3 wraiths[3] = {{-6,0,3},{8,0,8},{-14,0,-2}};
static float world_clock = 0.0f;
static float invulnerability = 0.0f;
static bool previous_a = false, previous_b = false, previous_start = false;
static const char *status_message = "Find the village elder.";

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

static float distance_xz(float ax,float az,float bx,float bz) {
    float x=ax-bx, z=az-bz;
    return sqrtf(x*x+z*z);
}

static void lantern_draw(float x,float z,float phase) {
    glPushMatrix();
    glTranslatef(x,0.72f+0.10f*sinf(phase),z);
    glRotatef(world_clock*35.0f,0,1,0);
    glColor3f(0.95f,0.55f,0.16f);
    glBegin(GL_TRIANGLES);
      glVertex3f(0,.52f,0); glVertex3f(-.25f,0,-.20f); glVertex3f(.25f,0,-.20f);
      glVertex3f(0,.52f,0); glVertex3f(.25f,0,-.20f); glVertex3f(.25f,0,.20f);
      glVertex3f(0,.52f,0); glVertex3f(.25f,0,.20f); glVertex3f(-.25f,0,.20f);
      glVertex3f(0,.52f,0); glVertex3f(-.25f,0,.20f); glVertex3f(-.25f,0,-.20f);
    glEnd();
    glColor3f(1.0f,.88f,.43f);
    glBegin(GL_TRIANGLES);
      glVertex3f(0,.37f,0); glVertex3f(-.10f,.12f,-.08f); glVertex3f(.10f,.12f,-.08f);
      glVertex3f(0,.37f,0); glVertex3f(.10f,.12f,-.08f); glVertex3f(.10f,.12f,.08f);
      glVertex3f(0,.37f,0); glVertex3f(.10f,.12f,.08f); glVertex3f(-.10f,.12f,.08f);
      glVertex3f(0,.37f,0); glVertex3f(-.10f,.12f,.08f); glVertex3f(-.10f,.12f,-.08f);
    glEnd();
    glPopMatrix();
}

static void elder_draw(void) {
    glPushMatrix(); glTranslatef(1.5f,0,-1.2f);
    glColor3f(.30f,.39f,.48f); mesh_draw(&COAT);
    glColor3f(.76f,.63f,.46f);
    glPushMatrix(); glTranslatef(0,1.18f,-.02f); mesh_draw(&HEAD); glPopMatrix();
    glPopMatrix();
}

static void wraith_draw(V3 p,unsigned i) {
    float bob=.18f*sinf(world_clock*2.7f+(float)i);
    glPushMatrix(); glTranslatef(p.x,1.0f+bob,p.z);
    glColor3f(.22f,.34f,.43f);
    glBegin(GL_TRIANGLES);
      glVertex3f(0,.65f,0); glVertex3f(-.42f,-.25f,0); glVertex3f(.42f,-.25f,0);
      glVertex3f(0,.65f,0); glVertex3f(.42f,-.25f,0); glVertex3f(0,-.42f,.28f);
      glVertex3f(0,.65f,0); glVertex3f(0,-.42f,.28f); glVertex3f(-.42f,-.25f,0);
      glVertex3f(-.42f,-.25f,0); glVertex3f(0,-.42f,.28f); glVertex3f(.42f,-.25f,0);
    glEnd();
    glColor3f(.78f,.82f,.62f);
    glBegin(GL_TRIANGLES);
      glVertex3f(-.16f,.12f,.17f); glVertex3f(-.06f,.12f,.18f); glVertex3f(-.11f,.22f,.18f);
      glVertex3f(.06f,.12f,.18f); glVertex3f(.16f,.12f,.17f); glVertex3f(.11f,.22f,.18f);
    glEnd();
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
    elder_draw();
    for (unsigned i=0;i<5;i++)
        if (!lantern_found[i]) lantern_draw(lantern_spots[i].x,lantern_spots[i].z,(float)i);
    for (unsigned i=0;i<3;i++) wraith_draw(wraiths[i],i);
    player_draw();
}

/* Small collision set keeps the village navigable without a heavyweight
   physics system. The forest edge and buildings are solid. */
static bool blocked(float x,float z) {
    if (x < -WORLD_LIMIT || x > WORLD_LIMIT || z < -WORLD_LIMIT || z > WORLD_LIMIT) return true;
    if (distance_xz(x,z,5.2f,-4.5f)<1.9f) return true;
    if (distance_xz(x,z,9.0f,1.0f)<1.8f) return true;
    if (distance_xz(x,z,-3.7f,-5.5f)<1.8f) return true;
    const float tx[10]={-13,-9,-3,4,12,15,14,-14,-13,10};
    const float tz[10]={-13,-15,-15,-15,-12,-5,7,5,13,14};
    for (unsigned i=0;i<10;i++) if (distance_xz(x,z,tx[i],tz[i])<.75f) return true;
    return false;
}

static void begin_dialogue(unsigned page) {
    dialogue_page=page;
    game_mode=MODE_DIALOGUE;
}

static void interact(void) {
    for (unsigned i=0;i<5;i++) {
        if (!lantern_found[i] &&
            distance_xz(player.x,player.z,lantern_spots[i].x,lantern_spots[i].z)<1.7f) {
            lantern_found[i]=true; lantern_count++;
            status_message="An ember-lantern is warm in your hands.";
            message_timer=180;
            return;
        }
    }
    if (distance_xz(player.x,player.z,1.5f,-1.2f)<2.2f) {
        met_elder=true;
        begin_dialogue(lantern_count==5 ? 2 : 1);
        return;
    }
    if (distance_xz(player.x,player.z,-8.0f,-10.0f)<3.0f) {
        if (lantern_count==5) {
            beacon_restored=true; game_mode=MODE_ENDING;
        } else begin_dialogue(3);
        return;
    }
    status_message="Nothing nearby. Follow the warm lights.";
    message_timer=100;
}

static void update_game(void) {
    joypad_inputs_t in=joypad_get_inputs(JOYPAD_PORT_1);
    joypad_buttons_t b=joypad_get_buttons_held(JOYPAD_PORT_1);
    bool press_a=b.a && !previous_a;
    bool press_b=b.b && !previous_b;
    bool press_start=b.start && !previous_start;
    previous_a=b.a; previous_b=b.b; previous_start=b.start;

    world_clock += 1.0f/60.0f;
    if (message_timer) message_timer--;
    if (invulnerability>0) invulnerability-=1.0f/60.0f;

    if (game_mode==MODE_TITLE) {
        if (press_start || press_a) {
            game_mode=MODE_PLAY;
            status_message="Find the village elder.";
            message_timer=180;
        }
        return;
    }
    if (game_mode==MODE_PAUSE) {
        if (press_start || press_b) game_mode=MODE_PLAY;
        return;
    }
    if (game_mode==MODE_ENDING) {
        if (press_start || press_a) {
            game_mode=MODE_TITLE;
            player=(V3){0,0,4}; lantern_count=0; health=3;
            for (unsigned i=0;i<5;i++) lantern_found[i]=false;
            met_elder=false; beacon_restored=false;
        }
        return;
    }
    if (game_mode==MODE_DIALOGUE) {
        if (press_a || press_b || press_start) game_mode=MODE_PLAY;
        return;
    }
    if (press_start) { game_mode=MODE_PAUSE; return; }
    if (press_a) { interact(); return; }

    float sx=(float)in.stick_x/128.0f, sy=(float)in.stick_y/128.0f;
    if (fabsf(sx)<.12f) sx=0;
    if (fabsf(sy)<.12f) sy=0;
    float fx=sinf(camera_yaw), fz=-cosf(camera_yaw);
    float rx=cosf(camera_yaw), rz=sinf(camera_yaw);
    float dx=(rx*sx+fx*sy)*.105f, dz=(rz*sx+fz*sy)*.105f;
    float nx=player.x+dx, nz=player.z+dz;
    if (!blocked(nx,player.z)) player.x=nx;
    if (!blocked(player.x,nz)) player.z=nz;
    if (sx!=0 || sy!=0) player_yaw=atan2f(dx,dz)*(180.0f/PI);

    if (b.c_left) camera_yaw-=.028f;
    if (b.c_right) camera_yaw+=.028f;
    if (b.c_up && camera_distance>5) camera_distance-=.06f;
    if (b.c_down && camera_distance<12) camera_distance+=.06f;

    /* Mist-wraiths drift toward Tavi. A short invulnerability window prevents
       rapid repeated hits; losing all hearts returns the courier to the square. */
    for (unsigned i=0;i<3;i++) {
        float ex=player.x-wraiths[i].x, ez=player.z-wraiths[i].z;
        float d=sqrtf(ex*ex+ez*ez);
        if (d>0.01f && d<11.0f) {
            float step=.012f;
            wraiths[i].x+=ex/d*step; wraiths[i].z+=ez/d*step;
        }
        if (d<.85f && invulnerability<=0) {
            if (health) health--;
            invulnerability=1.5f;
            if (!health) {
                health=3; player=(V3){0,0,4};
                status_message="The mist carried you back to the village.";
                message_timer=180;
            } else {
                status_message="A wraith struck you. Keep moving!";
                message_timer=100;
            }
        }
    }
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

    /* RDP text is drawn after the 3D pass for a crisp, readable HUD. */
    if (game_mode==MODE_TITLE) {
        rdpq_text_printf(NULL,FONT_BUILTIN,76,72,"THE LANTERNS OF");
        rdpq_text_printf(NULL,FONT_BUILTIN,88,88,"BRACKENMERE");
        rdpq_text_printf(NULL,FONT_BUILTIN,65,132,"A - BEGIN   START - BEGIN");
    } else if (game_mode==MODE_PAUSE) {
        rdpq_text_printf(NULL,FONT_BUILTIN,130,100,"PAUSED");
        rdpq_text_printf(NULL,FONT_BUILTIN,70,122,"START OR B - RETURN");
    } else if (game_mode==MODE_DIALOGUE) {
        rdpq_text_printf(NULL,FONT_BUILTIN,8,174,"ELDER: The beacon has gone cold.");
        if (dialogue_page==1)
            rdpq_text_printf(NULL,FONT_BUILTIN,8,188,"Find the five ember-lanterns. A - CONTINUE");
        else if (dialogue_page==2)
            rdpq_text_printf(NULL,FONT_BUILTIN,8,188,"You found them all! Light the beacon. A - CLOSE");
        else
            rdpq_text_printf(NULL,FONT_BUILTIN,8,188,"The five lights are scattered across Brackenmere. A - CLOSE");
    } else if (game_mode==MODE_ENDING) {
        rdpq_text_printf(NULL,FONT_BUILTIN,62,82,"THE BEACON BURNS AGAIN");
        rdpq_text_printf(NULL,FONT_BUILTIN,48,104,"The mist retreats from Brackenmere.");
        rdpq_text_printf(NULL,FONT_BUILTIN,66,142,"A - PLAY AGAIN  START - TITLE");
    } else {
        rdpq_text_printf(NULL,FONT_BUILTIN,6,6,"EMBER-LANTERNS: %d / 5",lantern_count);
        rdpq_text_printf(NULL,FONT_BUILTIN,6,18,"HEARTS: %d   START: PAUSE",health);
        if (message_timer)
            rdpq_text_printf(NULL,FONT_BUILTIN,6,211,"%s",status_message);
        else if (!met_elder)
            rdpq_text_printf(NULL,FONT_BUILTIN,6,211,"A - SPEAK TO THE ELDER");
        else if (lantern_count<5)
            rdpq_text_printf(NULL,FONT_BUILTIN,6,211,"A - COLLECT LANTERN / TALK");
        else
            rdpq_text_printf(NULL,FONT_BUILTIN,6,211,"RETURN TO THE BEACON - A");
    }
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
