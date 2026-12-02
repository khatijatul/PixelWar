
#include <GL/freeglut.h>
#include <sqlite3.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <cstdint>
#include <random>

#ifdef _WIN32
#include <windows.h>
#endif

// PixelWar Enhanced: polished 2D arcade space shooter.
// Controls: arrows/WASD move, Space shoot, P pause, Enter start, Esc menu.

static const int W = 1280, H = 720;
static const float PI = 3.1415926535f;
enum Screen { MENU, PLAYING, PAUSED, GAME_OVER, LEADERBOARD, GRAPHICS_LAB, REGISTER_SCREEN, LOGIN_SCREEN, PROFILE_SCREEN };
Screen screen = MENU;

struct Star { float x,y,speed,size,phase; };
struct Particle { float x,y,vx,vy,life,maxLife,size; float r,g,b; };
struct Bullet { float x,y,vy; bool enemy; float radius; };
struct Enemy { float x,y,vx,vy,hp,maxHp,radius; int type; float phase; };
struct Power { float x,y,vy; int type; float spin; };
std::vector<Star> stars;
std::vector<Particle> particles;
std::vector<Bullet> bullets;
std::vector<Enemy> enemies;
std::vector<Power> powers;

float playerX = W*0.5f, playerY = 92, playerSpeed = 440;
float playerHP = 100, shield = 0;
float shootCooldown = 0, enemyTimer = 0, powerTimer = 13, bossTimer = 0;
float elapsed = 0, shake = 0, flash = 0;
int score = 0, level = 1, kills = 0, bestScore = 0, difficulty = 1;
bool keys[256] = {}, specialKeys[256] = {};
bool bossActive = false;
float bossX = W/2, bossY = H+120, bossHP = 500, bossMaxHP = 500, bossDir = 1;
std::string playerName = "Guest";
int currentUserId = -1;
bool guestMode = true;
std::string authUsername, authEmail, authPassword, loginIdentifier, loginPassword, authMessage;
int authField = 0;
std::string notice = "PRESS ENTER TO START";
float noticeTimer = 0;
sqlite3* db = nullptr;
int lastTime = 0;

float rnd(float a,float b){ return a + (b-a)*(float(rand())/float(RAND_MAX)); }
float clampf(float v,float a,float b){ return std::max(a,std::min(b,v)); }


// Salted SHA-256 password hashing. The random salt is stored separately per account.
uint32_t rotr32(uint32_t x, uint32_t n){ return (x>>n)|(x<<(32-n)); }
std::string sha256(const std::string& input){
    static const uint32_t K[64]={
      0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
      0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
      0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
      0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
      0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
      0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
      0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
      0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    std::vector<uint8_t> msg(input.begin(),input.end()); uint64_t bits=(uint64_t)msg.size()*8;
    msg.push_back(0x80); while(msg.size()%64!=56)msg.push_back(0);
    for(int i=7;i>=0;i--)msg.push_back((uint8_t)(bits>>(i*8)));
    uint32_t h[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    for(size_t off=0;off<msg.size();off+=64){
      uint32_t w[64]; for(int i=0;i<16;i++)w[i]=(uint32_t(msg[off+i*4])<<24)|(uint32_t(msg[off+i*4+1])<<16)|(uint32_t(msg[off+i*4+2])<<8)|msg[off+i*4+3];
      for(int i=16;i<64;i++){uint32_t s0=rotr32(w[i-15],7)^rotr32(w[i-15],18)^(w[i-15]>>3);uint32_t s1=rotr32(w[i-2],17)^rotr32(w[i-2],19)^(w[i-2]>>10);w[i]=w[i-16]+s0+w[i-7]+s1;}
      uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
      for(int i=0;i<64;i++){uint32_t S1=rotr32(e,6)^rotr32(e,11)^rotr32(e,25),ch=(e&f)^(~e&g),t1=hh+S1+ch+K[i]+w[i];uint32_t S0=rotr32(a,2)^rotr32(a,13)^rotr32(a,22),maj=(a&b)^(a&c)^(b&c),t2=S0+maj;hh=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;}
      h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=hh;
    }
    std::ostringstream out;out<<std::hex<<std::setfill('0');for(uint32_t v:h)out<<std::setw(8)<<v;return out.str();
}
std::string makeSalt(){
    std::random_device rd; std::ostringstream s; s<<std::hex;
    for(int i=0;i<4;i++){
    s<<rd(); 
    }
    return s.str();
}
std::string passwordHash(const std::string& salt,const std::string& password){
    std::string h=sha256(salt+password);
    for(int i=0;i<10000;i++)h=sha256(salt+h+password);
    return h;
}

void dbExec(const char* sql){ char* err=nullptr; if(db && sqlite3_exec(db,sql,nullptr,nullptr,&err)!=SQLITE_OK){ if(err) sqlite3_free(err); } }
void initDB(){
    if(sqlite3_open("pixelwar.db",&db)==SQLITE_OK){
        dbExec("CREATE TABLE IF NOT EXISTS users(id INTEGER PRIMARY KEY AUTOINCREMENT, username TEXT NOT NULL COLLATE NOCASE UNIQUE, email TEXT NOT NULL COLLATE NOCASE UNIQUE, password_hash TEXT NOT NULL, salt TEXT NOT NULL, created_at TEXT DEFAULT CURRENT_TIMESTAMP);");
        dbExec("CREATE TABLE IF NOT EXISTS scores(id INTEGER PRIMARY KEY AUTOINCREMENT, player TEXT NOT NULL, score INTEGER NOT NULL, level INTEGER NOT NULL, created_at TEXT DEFAULT CURRENT_TIMESTAMP, user_id INTEGER REFERENCES users(id));");
        // Upgrade older databases created by PixelWar Enhanced.
        bool hasUserId=false;
        sqlite3_stmt* cols=nullptr;
        if(sqlite3_prepare_v2(db,"PRAGMA table_info(scores)",-1,&cols,nullptr)==SQLITE_OK){
            while(sqlite3_step(cols)==SQLITE_ROW){
                const char* col=(const char*)sqlite3_column_text(cols,1);
                if(col && std::string(col)=="user_id")hasUserId=true;
            }
        }
        sqlite3_finalize(cols);
        if(!hasUserId)dbExec("ALTER TABLE scores ADD COLUMN user_id INTEGER REFERENCES users(id);");
        sqlite3_stmt* st=nullptr;
        if(sqlite3_prepare_v2(db,"SELECT COALESCE(MAX(score),0) FROM scores",-1,&st,nullptr)==SQLITE_OK)
            if(sqlite3_step(st)==SQLITE_ROW) bestScore=sqlite3_column_int(st,0);
        sqlite3_finalize(st);
    }
}
bool registerAccount(){
    if(!db){authMessage="Database is unavailable.";return false;}
    if(authUsername.empty()||authEmail.empty()||authPassword.size()<6){authMessage="Fill all fields. Password needs 6+ characters.";return false;}
    if(authEmail.find('@')==std::string::npos){authMessage="Enter a valid email address.";return false;}
    std::string salt=makeSalt(), hash=passwordHash(salt,authPassword);
    sqlite3_stmt* st=nullptr;
    const char* sql="INSERT INTO users(username,email,password_hash,salt) VALUES(?,?,?,?)";
    if(sqlite3_prepare_v2(db,sql,-1,&st,nullptr)!=SQLITE_OK){authMessage="Database error.";return false;}
    sqlite3_bind_text(st,1,authUsername.c_str(),-1,SQLITE_TRANSIENT);
    sqlite3_bind_text(st,2,authEmail.c_str(),-1,SQLITE_TRANSIENT);
    sqlite3_bind_text(st,3,hash.c_str(),-1,SQLITE_TRANSIENT);
    sqlite3_bind_text(st,4,salt.c_str(),-1,SQLITE_TRANSIENT);
    bool ok=sqlite3_step(st)==SQLITE_DONE;sqlite3_finalize(st);
    if(!ok){authMessage="Username or email already exists.";return false;}
    authMessage="Registration successful. Please login.";authUsername.clear();authEmail.clear();authPassword.clear();return true;
}
bool loginAccount(){
    if(!db){authMessage="Database is unavailable.";return false;}
    sqlite3_stmt* st=nullptr;
    const char* sql="SELECT id,username,password_hash,salt FROM users WHERE username=? COLLATE NOCASE OR email=? COLLATE NOCASE LIMIT 1";
    if(sqlite3_prepare_v2(db,sql,-1,&st,nullptr)!=SQLITE_OK){authMessage="Database error.";return false;}
    sqlite3_bind_text(st,1,loginIdentifier.c_str(),-1,SQLITE_TRANSIENT);
    sqlite3_bind_text(st,2,loginIdentifier.c_str(),-1,SQLITE_TRANSIENT);
    bool ok=false;
    if(sqlite3_step(st)==SQLITE_ROW){
        int id=sqlite3_column_int(st,0);std::string username=(const char*)sqlite3_column_text(st,1);
        std::string stored=(const char*)sqlite3_column_text(st,2),salt=(const char*)sqlite3_column_text(st,3);
        if(passwordHash(salt,loginPassword)==stored){currentUserId=id;playerName=username;guestMode=false;authMessage="Login successful.";ok=true;}
    }
    sqlite3_finalize(st);
    if(!ok)authMessage="Invalid username/email or password.";
    else{loginIdentifier.clear();loginPassword.clear();screen=MENU;}
    return ok;
}
void logoutAccount(){currentUserId=-1;guestMode=true;playerName="Guest";authMessage="Logged out. Guest mode enabled.";screen=MENU;}
void saveScore(){
    if(!db || score<=0) return;
    sqlite3_stmt* st=nullptr;
    if(sqlite3_prepare_v2(db,"INSERT INTO scores(player,score,level,user_id) VALUES(?,?,?,?)",-1,&st,nullptr)==SQLITE_OK){
        sqlite3_bind_text(st,1,playerName.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_bind_int(st,2,score); sqlite3_bind_int(st,3,level); if(currentUserId>=0)sqlite3_bind_int(st,4,currentUserId);else sqlite3_bind_null(st,4);
        sqlite3_step(st);
    }
    sqlite3_finalize(st); bestScore=std::max(bestScore,score);
}
void resetGame(){
    playerX=W/2; playerY=92; playerHP=100; shield=0; score=0; level=1; kills=0;
    elapsed=0; shootCooldown=0; enemyTimer=.8f; powerTimer=12; bossTimer=0;
    bossActive=false; bossX=W/2; bossY=H+120; bossHP=bossMaxHP=500;
    bullets.clear(); enemies.clear(); powers.clear(); particles.clear();
}
void initStars(){
    stars.clear();
    for(int i=0;i<170;i++) stars.push_back({rnd(0,W),rnd(0,H),rnd(22,105),rnd(1,3.2f),rnd(0,PI*2)});
}
void particleBurst(float x,float y,int n,float r,float g,float b,float force=170){
    for(int i=0;i<n;i++){ float a=rnd(0,2*PI), sp=rnd(force*.2f,force);
        particles.push_back({x,y,std::cos(a)*sp,std::sin(a)*sp,rnd(.25f,.8f),.8f,rnd(1.5f,5),r,g,b}); }
}
void circle(float x,float y,float radius,int segments=32){
    glBegin(GL_TRIANGLE_FAN); glVertex2f(x,y);
    for(int i=0;i<=segments;i++){ float a=2*PI*i/segments; glVertex2f(x+std::cos(a)*radius,y+std::sin(a)*radius); }
    glEnd();
}
void ring(float x,float y,float radius,float width,float r,float g,float b,float alpha=1){
    glColor4f(r,g,b,alpha); glLineWidth(width); glBegin(GL_LINE_LOOP);
    for(int i=0;i<64;i++){float a=2*PI*i/64;glVertex2f(x+std::cos(a)*radius,y+std::sin(a)*radius);} glEnd();
}
void rect(float x,float y,float w,float h,float r,float g,float b,float a=1){
    glColor4f(r,g,b,a); glBegin(GL_QUADS); glVertex2f(x,y);glVertex2f(x+w,y);glVertex2f(x+w,y+h);glVertex2f(x,y+h);glEnd();
}
void line(float x1,float y1,float x2,float y2,float r,float g,float b,float a=1,float width=1){
    glColor4f(r,g,b,a);glLineWidth(width);glBegin(GL_LINES);glVertex2f(x1,y1);glVertex2f(x2,y2);glEnd();
}
void text(float x,float y,const std::string& s,void* font=GLUT_BITMAP_HELVETICA_18,float r=1,float g=1,float b=1){
    glColor3f(r,g,b);glRasterPos2f(x,y);for(char c:s)glutBitmapCharacter(font,c);
}
void centered(float y,const std::string& s,void* font=GLUT_BITMAP_HELVETICA_18,float r=1,float g=1,float b=1){
    int width=0;for(char c:s)width+=glutBitmapWidth(font,c);text((W-width)/2.0f,y,s,font,r,g,b);
}
void roundedPanel(float x,float y,float w,float h){
    rect(x+10,y,w-20,h,.035f,.07f,.15f,.94f);
    rect(x,y+10,w,h-20,.035f,.07f,.15f,.94f);
    circle(x+10,y+10,10); circle(x+w-10,y+10,10); circle(x+10,y+h-10,10); circle(x+w-10,y+h-10,10);
    rect(x+1,y+h-3,w-2,2,.12f,.68f,.95f,.65f);
}
void drawBackground(float dt){
    rect(0,0,W,H,.012f,.022f,.075f);
    // Nebula glows
    for(int i=0;i<7;i++){
        float x=150+i*190+std::sin(elapsed*.12f+i)*35;
        glColor4f(.08f,.18f,.42f,.07f); circle(x,450+std::sin(elapsed*.18f+i)*60,115+i%3*24,48);
    }
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE);
    for(auto &s:stars){
        s.y-=s.speed*dt; s.phase+=dt*2;
        if(s.y<0){s.y=H;s.x=rnd(0,W);}
        float a=.35f+.55f*(.5f+.5f*std::sin(s.phase));
        glColor4f(.48f,.78f,1,a); circle(s.x,s.y,s.size,8);
    }
    // distant moving grid streaks
    for(int i=0;i<18;i++){float y=fmod(i*49+elapsed*32,H);line(0,y,W,y,.08f,.2f,.35f,.10f,.5f);}
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDisable(GL_BLEND);
}
void drawShip(float x,float y,float scale,bool enemyShip=false){
    glPushMatrix();glTranslatef(x,y,0);glScalef(scale,scale,1);
    // engine flame
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);
    glColor4f(.15f,.65f,1,.55f);glBegin(GL_TRIANGLES);glVertex2f(-10,-20);glVertex2f(0,-49-rnd(0,9));glVertex2f(10,-20);glEnd();
    glColor4f(.3f,.9f,1,.8f);glBegin(GL_TRIANGLES);glVertex2f(-4,-20);glVertex2f(0,-38-rnd(0,7));glVertex2f(4,-20);glEnd();
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    if(!enemyShip){
        glColor3f(.12f,.68f,1);glBegin(GL_POLYGON);glVertex2f(0,35);glVertex2f(24,2);glVertex2f(18,-20);glVertex2f(0,-10);glVertex2f(-18,-20);glVertex2f(-24,2);glEnd();
        glColor3f(.68f,.9f,1);glBegin(GL_TRIANGLES);glVertex2f(0,29);glVertex2f(8,0);glVertex2f(-8,0);glEnd();
        glColor3f(.08f,.22f,.5f);glBegin(GL_QUADS);glVertex2f(-5,-7);glVertex2f(5,-7);glVertex2f(11,-19);glVertex2f(-11,-19);glEnd();
        glColor3f(.25f,.95f,1);circle(0,7,5);
        glColor4f(.1f,.7f,1,.8f);ring(0,0,29,2,.1f,.65f,1,.55f);
    }else{
        glColor3f(1,.24f,.34f);glBegin(GL_POLYGON);glVertex2f(0,26);glVertex2f(30,7);glVertex2f(22,-19);glVertex2f(0,-10);glVertex2f(-22,-19);glVertex2f(-30,7);glEnd();
        glColor3f(1,.7f,.36f);glBegin(GL_TRIANGLES);glVertex2f(0,18);glVertex2f(8,-2);glVertex2f(-8,-2);glEnd();
        glColor3f(.5f,.03f,.18f);circle(0,4,6);
    }
    glDisable(GL_BLEND);glPopMatrix();
}
void drawBoss(){
    glPushMatrix();glTranslatef(bossX,bossY,0);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);
    glColor4f(1,.05f,.18f,.17f);circle(0,0,105,64);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor3f(.35f,.08f,.25f);glBegin(GL_POLYGON);
    glVertex2f(-100,35);glVertex2f(-62,78);glVertex2f(-20,58);glVertex2f(0,88);glVertex2f(20,58);glVertex2f(62,78);glVertex2f(100,35);glVertex2f(82,-35);glVertex2f(35,-62);glVertex2f(0,-45);glVertex2f(-35,-62);glVertex2f(-82,-35);glEnd();
    glColor3f(1,.2f,.3f);glBegin(GL_TRIANGLES);glVertex2f(-100,35);glVertex2f(-65,12);glVertex2f(-82,-35);glVertex2f(100,35);glVertex2f(65,12);glVertex2f(82,-35);glEnd();
    glColor3f(1,.7f,.3f);circle(0,8,24);glColor3f(.18f,.02f,.08f);circle(0,8,12);
    glColor3f(1,.12f,.25f);ring(0,0,96,3,1,.1f,.25f,.9f);
    glDisable(GL_BLEND);glPopMatrix();
    rect(W/2-190,H-95,380,12,.14f,.03f,.08f);rect(W/2-190,H-95,380*(bossHP/bossMaxHP),12,1,.16f,.28f);
    centered(H-72,"OVERLORD  //  CORE INTEGRITY",GLUT_BITMAP_HELVETICA_12,1,.55f,.6f);
}
void drawHUD(){
    roundedPanel(24,H-100,280,70);text(44,H-57,"PILOT",GLUT_BITMAP_HELVETICA_12,.35f,.75f,1);
    text(44,H-82,playerName+"  |  LV "+std::to_string(level),GLUT_BITMAP_HELVETICA_18);
    roundedPanel(W-310,H-100,286,70);text(W-288,H-57,"SCORE",GLUT_BITMAP_HELVETICA_12,.35f,.75f,1);
    text(W-288,H-82,std::to_string(score),GLUT_BITMAP_HELVETICA_18,1,.85f,.35f);
    // health
    text(34,34,"HULL",GLUT_BITMAP_HELVETICA_12,.65f,.8f,1);
    rect(34,16,190,9,.12f,.16f,.25f);rect(34,16,190*(playerHP/100),9,.15f,.85f,.55f);
    if(shield>0){text(245,20,"SHIELD "+std::to_string((int)shield)+"s",GLUT_BITMAP_HELVETICA_12,.25f,.8f,1);}
    text(W-170,25,"BEST  "+std::to_string(bestScore),GLUT_BITMAP_HELVETICA_12,.5f,.7f,.9f);
}
void drawMenu(){
    drawBackground(.016f);
    // decorative ship and rings
    glPushMatrix();glTranslatef(W/2,435,0);glRotatef(std::sin(elapsed*.6f)*5,0,0,1);glScalef(1.65f,1.65f,1);drawShip(0,0,1,false);glPopMatrix();
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);
    ring(W/2,430,100,2,.12f,.55f,1,.45f);ring(W/2,430,128,1,.12f,.35f,.9f,.25f);
    glDisable(GL_BLEND);
    centered(610,"PIXELWAR",GLUT_BITMAP_TIMES_ROMAN_24,.35f,.82f,1);
    centered(575,"GALACTIC DEFENSE INITIATIVE",GLUT_BITMAP_HELVETICA_12,.55f,.68f,.88f);
    roundedPanel(W/2-235,80,470,275);
    centered(315,"READY FOR DEPLOYMENT?",GLUT_BITMAP_HELVETICA_18,1,.82f,.38f);
    centered(270,guestMode?"[ ENTER ]   PLAY AS GUEST":"[ ENTER ]   START MISSION",GLUT_BITMAP_HELVETICA_18,1,1,1);
    centered(230,"[ L ]   LEADERBOARD     [ R ]   REGISTER",GLUT_BITMAP_HELVETICA_18,.65f,.85f,1);
    centered(190,"[ I ] LOGIN   [ P ] PROFILE   [ O ] LOGOUT",GLUT_BITMAP_HELVETICA_18,.65f,.85f,1);
    centered(150,"[ G ] GRAPHICS LAB   [ 1 / 2 / 3 ] DIFFICULTY",GLUT_BITMAP_HELVETICA_12,.5f,.72f,.9f);
    std::string d="CURRENT: "+std::string(difficulty==0?"EASY":difficulty==1?"NORMAL":"HARD");
    centered(122,d,GLUT_BITMAP_HELVETICA_12,1,.65f,.3f);
    centered(95,guestMode?"MODE: GUEST":"SIGNED IN: "+playerName,GLUT_BITMAP_HELVETICA_12,.35f,.8f,1);
    centered(42,"ARROWS / WASD MOVE   SPACE FIRE   P PAUSE   ESC MENU",GLUT_BITMAP_HELVETICA_12,.35f,.55f,.7f);
}
void drawLeaderboard(){
    drawBackground(.016f);centered(600,"HALL OF LEGENDS",GLUT_BITMAP_TIMES_ROMAN_24,.35f,.82f,1);
    roundedPanel(280,100,720,430);
    text(340,485,"RANK",GLUT_BITMAP_HELVETICA_12,.4f,.7f,1);text(500,485,"PILOT",GLUT_BITMAP_HELVETICA_12,.4f,.7f,1);text(790,485,"SCORE",GLUT_BITMAP_HELVETICA_12,.4f,.7f,1);
    sqlite3_stmt* st=nullptr;int row=0;
    if(db && sqlite3_prepare_v2(db,"SELECT player,MAX(score),MAX(level) FROM scores GROUP BY COALESCE(user_id,player) ORDER BY MAX(score) DESC LIMIT 10",-1,&st,nullptr)==SQLITE_OK){
        while(sqlite3_step(st)==SQLITE_ROW && row<10){
            float y=450-row*32;
            if(row==0) rect(320,y-10,640,25,.2f,.18f,.07f,.55f);
            text(350,y,std::to_string(row+1),GLUT_BITMAP_HELVETICA_18,row==0?1:.7f,.8f,.9f);
            text(500,y,(const char*)sqlite3_column_text(st,0),GLUT_BITMAP_HELVETICA_18);
            text(790,y,std::to_string(sqlite3_column_int(st,1))+"  /  LV "+std::to_string(sqlite3_column_int(st,2)),GLUT_BITMAP_HELVETICA_18,1,.8f,.35f);
            row++;
        }
    } sqlite3_finalize(st);
    if(row==0)centered(420,"NO RECORDS YET. BE THE FIRST PILOT.",GLUT_BITMAP_HELVETICA_18,.6f,.75f,.9f);
    centered(65,"PRESS ESC TO RETURN",GLUT_BITMAP_HELVETICA_12,.45f,.7f,.9f);
}
void drawLab(){
    drawBackground(.016f);centered(630,"GRAPHICS LAB // REAL-TIME RENDERING",GLUT_BITMAP_TIMES_ROMAN_24,.35f,.82f,1);
    roundedPanel(110,120,1060,440);
    text(165,500,"LINE RASTERIZATION",GLUT_BITMAP_HELVETICA_18,1,.75f,.35f);
    // DDA visual
    line(190,420,470,340,.2f,.75f,1,1,2);
    glColor3f(.2f,.75f,1);for(int i=0;i<=28;i++){float x=190+i*10,y=420-i*2.857f;circle(x,y,3,8);}
    text(190,300,"DDA: incremental floating-point steps",GLUT_BITMAP_HELVETICA_12,.6f,.8f,1);
    // Bresenham points
    for(int i=0;i<=28;i++){float x=590+i*9,y=410-i*2.5f;rect(x-3,y-3,6,6,1,.45f,.25f);}
    line(590,410,842,340,1,.3f,.2f,.6f,1);
    text(590,300,"BRESENHAM: integer error accumulation",GLUT_BITMAP_HELVETICA_12,.6f,.8f,1);
    // midpoint circle
    glColor3f(.3f,1,.65f);glBegin(GL_POINTS);
    int cx=1000,cy=400,r=62,x=0,y=r,p=1-r;
    while(x<=y){glVertex2i(cx+x,cy+y);glVertex2i(cx-x,cy+y);glVertex2i(cx+x,cy-y);glVertex2i(cx-x,cy-y);glVertex2i(cx+y,cy+x);glVertex2i(cx-y,cy+x);glVertex2i(cx+y,cy-x);glVertex2i(cx-y,cy-x);if(p<0)p+=2*x+3;else{p+=2*(x-y)+5;y--;}x++;}
    glEnd();text(925,300,"MIDPOINT CIRCLE: 8-way symmetry",GLUT_BITMAP_HELVETICA_12,.6f,.8f,1);
    centered(195,"TRANSFORMATIONS: TRANSLATION  |  ROTATION  |  SCALING  |  REFLECTION  |  SHEARING",GLUT_BITMAP_HELVETICA_12,.55f,.75f,.9f);
    centered(75,"PRESS ESC TO RETURN",GLUT_BITMAP_HELVETICA_12,.45f,.7f,.9f);
}

std::string masked(const std::string& s){return std::string(s.size(),'*');}
void drawAuth(bool registration){
    drawBackground(.016f);
    centered(620,registration?"CREATE PILOT ACCOUNT":"PILOT LOGIN",GLUT_BITMAP_TIMES_ROMAN_24,.35f,.82f,1);
    roundedPanel(300,150,680,390);
    int y=465;
    auto field=[&](const std::string& label,const std::string& value,int index){
        text(380,y,label,GLUT_BITMAP_HELVETICA_18,.65f,.82f,1);
        rect(570,y-12,330,34,.025f,.045f,.10f,1);
        if(authField==index)rect(570,y-12,3,34,.15f,.75f,1);
        text(585,y+1,value.empty()?"(type here)":value,GLUT_BITMAP_HELVETICA_18,value.empty()?.4f:1,value.empty()?.5f:1,1);
        y-=68;
    };
    if(registration){field("USERNAME",authUsername,0);field("EMAIL",authEmail,1);field("PASSWORD",masked(authPassword),2);}
    else{field("USERNAME / EMAIL",loginIdentifier,0);field("PASSWORD",masked(loginPassword),1);}
    centered(205,"TAB: NEXT FIELD   ENTER: SUBMIT   BACKSPACE: DELETE",GLUT_BITMAP_HELVETICA_12,.55f,.75f,.9f);
    centered(175,registration?"ESC: BACK TO MENU":"ESC: BACK TO MENU",GLUT_BITMAP_HELVETICA_12,.55f,.75f,.9f);
    if(!authMessage.empty())centered(125,authMessage,GLUT_BITMAP_HELVETICA_12,1,.72f,.35f);
}
void drawProfile(){
    drawBackground(.016f);centered(620,"PILOT PROFILE",GLUT_BITMAP_TIMES_ROMAN_24,.35f,.82f,1);
    roundedPanel(300,170,680,370);
    text(380,470,"PLAYER",GLUT_BITMAP_HELVETICA_12,.4f,.7f,1);
    text(570,470,playerName,GLUT_BITMAP_HELVETICA_18);
    int games=0,total=0,highest=0;
    if(db&&currentUserId>=0){
        sqlite3_stmt* st=nullptr;
        if(sqlite3_prepare_v2(db,"SELECT COUNT(*),COALESCE(SUM(score),0),COALESCE(MAX(score),0) FROM scores WHERE user_id=?",-1,&st,nullptr)==SQLITE_OK){
            sqlite3_bind_int(st,1,currentUserId);if(sqlite3_step(st)==SQLITE_ROW){games=sqlite3_column_int(st,0);total=sqlite3_column_int(st,1);highest=sqlite3_column_int(st,2);}
        }sqlite3_finalize(st);
    }else{
        sqlite3_stmt* st=nullptr;
        if(sqlite3_prepare_v2(db,"SELECT COUNT(*),COALESCE(SUM(score),0),COALESCE(MAX(score),0) FROM scores WHERE user_id IS NULL AND player='Guest'",-1,&st,nullptr)==SQLITE_OK)
            if(sqlite3_step(st)==SQLITE_ROW){games=sqlite3_column_int(st,0);total=sqlite3_column_int(st,1);highest=sqlite3_column_int(st,2);}
        sqlite3_finalize(st);
    }
    text(380,405,"GAMES PLAYED",GLUT_BITMAP_HELVETICA_12,.4f,.7f,1);text(570,405,std::to_string(games),GLUT_BITMAP_HELVETICA_18);
    text(380,345,"TOTAL SCORE",GLUT_BITMAP_HELVETICA_12,.4f,.7f,1);text(570,345,std::to_string(total),GLUT_BITMAP_HELVETICA_18);
    text(380,285,"HIGHEST SCORE",GLUT_BITMAP_HELVETICA_12,.4f,.7f,1);text(570,285,std::to_string(highest),GLUT_BITMAP_HELVETICA_18,1,.8f,.35f);
    centered(205,"PRESS ESC TO RETURN TO MENU",GLUT_BITMAP_HELVETICA_12,.55f,.75f,.9f);
}

void drawOverlay(const std::string& title,const std::string& subtitle){
    rect(0,0,W,H,.005f,.012f,.035f,.78f);roundedPanel(W/2-250, H/2-115,500,230);
    centered(H/2+45,title,GLUT_BITMAP_TIMES_ROMAN_24,1,.78f,.35f);
    centered(H/2+2,subtitle,GLUT_BITMAP_HELVETICA_18,.75f,.86f,1);
}
void drawGame(){
    drawBackground(.016f);
    // star streaks and objects
    for(auto &p:particles){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);glColor4f(p.r,p.g,p.b,clampf(p.life/p.maxLife,0,1));circle(p.x,p.y,p.size*clampf(p.life/p.maxLife,0,1),8);glDisable(GL_BLEND);}
    for(auto &b:bullets){
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);
        glColor4f(b.enemy?1:.2f,b.enemy?.2f:.8f,b.enemy?.3f:1,.25f);circle(b.x,b.y,8,12);
        rect(b.x-2,b.y-10,4,20,b.enemy?1:.45f,b.enemy?.25f:.9f,b.enemy?.3f:1);
        glDisable(GL_BLEND);
    }
    for(auto &e:enemies){drawShip(e.x,e.y,.8f+e.type*.08f,true);if(e.hp<e.maxHp){rect(e.x-22,e.y+34,44,4,.25f,.05f,.1f);rect(e.x-22,e.y+34,44*(e.hp/e.maxHp),4,1,.25f,.2f);}}
    for(auto &p:powers){
        glPushMatrix();glTranslatef(p.x,p.y,0);glRotatef(p.spin,0,0,1);
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);ring(0,0,17,3,.2f,1,.8f,.8f);glColor3f(.8f,.95f,1);circle(0,0,9);glDisable(GL_BLEND);
        glPopMatrix();
    }
    if(bossActive)drawBoss();
    drawShip(playerX,playerY,1,false);
    if(shield>0){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);ring(playerX,playerY,40+std::sin(elapsed*8)*3,3,.15f,.8f,1,.55f);glDisable(GL_BLEND);}
    drawHUD();
    if(screen==PAUSED)drawOverlay("MISSION PAUSED","Press P to continue  |  ESC for menu");
    if(screen==GAME_OVER)drawOverlay("MISSION FAILED","Press ENTER to deploy again  |  ESC for menu");
    if(noticeTimer>0){centered(H/2-190,notice,GLUT_BITMAP_HELVETICA_18,1,.75f,.35f);}
}
void spawnEnemy(){
    int type=rand()%3;float hp=(type==2?3:1)*(1+level*.12f);
    enemies.push_back({rnd(60,W-60),H+45,rnd(-35,35),-rnd(95,155)-level*5,hp,hp, type==2?24.f:19.f,type,rnd(0,6.28f)});
}
void fire(){
    bullets.push_back({playerX,playerY+35,650,false,4});
    // muzzle sparkle
    particleBurst(playerX,playerY+30,3,.3f,.8f,1,70);
}
void update(float dt){
    elapsed+=dt;shake=std::max(0.f,shake-dt*25);flash=std::max(0.f,flash-dt*2);
    if(screen==MENU||screen==LEADERBOARD||screen==GRAPHICS_LAB||screen==REGISTER_SCREEN||screen==LOGIN_SCREEN||screen==PROFILE_SCREEN){return;}
    if(screen!=PLAYING)return;
    if(keys['a']||keys['A']||specialKeys[GLUT_KEY_LEFT])playerX-=playerSpeed*dt;
    if(keys['d']||keys['D']||specialKeys[GLUT_KEY_RIGHT])playerX+=playerSpeed*dt;
    if(keys['w']||keys['W']||specialKeys[GLUT_KEY_UP])playerY+=playerSpeed*dt;
    if(keys['s']||keys['S']||specialKeys[GLUT_KEY_DOWN])playerY-=playerSpeed*dt;
    playerX=clampf(playerX,35,W-35);playerY=clampf(playerY,55,H-55);
    shootCooldown-=dt;if(keys[' ']&&shootCooldown<=0){fire();shootCooldown=.19f;}
    if(shield>0)shield-=dt;
    enemyTimer-=dt;
    float spawnRate= difficulty==0?1.25f:difficulty==1?.85f:.58f;
    if(enemyTimer<=0&&!bossActive){spawnEnemy();enemyTimer=spawnRate*std::max(.45f,1-level*.035f);}
    powerTimer-=dt;if(powerTimer<=0){powers.push_back({rnd(55,W-55),H+20,-95,rand()%2,0});powerTimer=rnd(14,22);}
    for(auto &e:enemies){e.phase+=dt*3;e.x+=e.vx*dt+std::sin(e.phase)*18*dt;e.y+=e.vy*dt;
        if(rand()%1000<3 && e.y<H-70)bullets.push_back({e.x,e.y-22,-260,true,5});
    }
    for(auto &b:bullets)b.y+=b.vy*dt;
    for(auto &p:powers){p.y+=p.vy*dt;p.spin+=dt*110;}
    for(auto &p:particles){p.x+=p.vx*dt;p.y+=p.vy*dt;p.vx*=.985f;p.vy*=.985f;p.life-=dt;}
    particles.erase(std::remove_if(particles.begin(),particles.end(),[](Particle&p){return p.life<=0;}),particles.end());
    // player bullets hit enemies/boss
    for(auto &b:bullets)if(!b.enemy){
        for(auto &e:enemies)if(e.hp>0&&std::hypot(b.x-e.x,b.y-e.y)<e.radius+5){e.hp-=1;b.y=H+100;particleBurst(b.x,b.y,2,.3f,.8f,1,50);}
        if(bossActive&&std::hypot(b.x-bossX,b.y-bossY)<95){bossHP-=1.4f;b.y=H+100;}
    }
    for(auto &e:enemies)if(e.hp<=0){score+=e.type==2?35:15;kills++;particleBurst(e.x,e.y,20,1,.25f,.22f,190);e.y=-100;}
    for(auto &e:enemies)if(e.y<playerY+28&&e.y>playerY-28&&std::abs(e.x-playerX)<30){
        if(shield<=0){playerHP-=15;shake=10;flash=.5f;}e.y=-100;particleBurst(e.x,e.y,16,1,.3f,.2f,180);
    }
    for(auto &b:bullets)if(b.enemy&&std::hypot(b.x-playerX,b.y-playerY)<24){
        if(shield<=0){playerHP-=8;shake=7;flash=.35f;}b.y=-100;particleBurst(playerX,playerY,8,1,.2f,.25f,120);
    }
    for(auto &p:powers)if(std::hypot(p.x-playerX,p.y-playerY)<35){if(p.type==0){playerHP=std::min(100.f,playerHP+25);notice="HULL REPAIRED +25";}else{shield=8;notice="ENERGY SHIELD ACTIVATED";}noticeTimer=1.8f;p.y=-100;particleBurst(p.x,p.y,18,.2f,1,.7f,150);}
    enemies.erase(std::remove_if(enemies.begin(),enemies.end(),[](Enemy&e){return e.y<-80||e.hp<=0;}),enemies.end());
    bullets.erase(std::remove_if(bullets.begin(),bullets.end(),[](Bullet&b){return b.y>H+30||b.y<-40;}),bullets.end());
    powers.erase(std::remove_if(powers.begin(),powers.end(),[](Power&p){return p.y<-30;}),powers.end());
    if(kills>=level*10){level++;kills=0;notice="SECTOR "+std::to_string(level)+" CLEARED";noticeTimer=2;}
    if(level>=3&&!bossActive&&bossTimer==0){bossActive=true;bossTimer=1;bossY=H+100;notice="WARNING: OVERLORD DETECTED";noticeTimer=2;}
    if(bossActive){bossY=std::max((float)(H-155),bossY-65*dt);bossX+=bossDir*125*dt;if(bossX>W-150||bossX<150)bossDir*=-1;
        static float bossShot=0;bossShot-=dt;if(bossShot<=0){for(int i=-2;i<=2;i++)bullets.push_back({bossX+i*22,bossY-65,-240,true,6});bossShot=.85f;}
        if(bossHP<=0){bossActive=false;score+=1000;particleBurst(bossX,bossY,100,1,.35f,.1f,330);notice="OVERLORD DESTROYED  +1000";noticeTimer=3;bossTimer=2;}
    }
    if(noticeTimer>0)noticeTimer-=dt;
    if(playerHP<=0){playerHP=0;saveScore();screen=GAME_OVER;}
}
void display(){
    glClear(GL_COLOR_BUFFER_BIT);glMatrixMode(GL_PROJECTION);glLoadIdentity();gluOrtho2D(0,W,0,H);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    if(screen==MENU)drawMenu();
    else if(screen==LEADERBOARD)drawLeaderboard();
    else if(screen==GRAPHICS_LAB)drawLab();
    else if(screen==REGISTER_SCREEN)drawAuth(true);
    else if(screen==LOGIN_SCREEN)drawAuth(false);
    else if(screen==PROFILE_SCREEN)drawProfile();
    else drawGame();
    glutSwapBuffers();
}
void timer(int){
    int now=glutGet(GLUT_ELAPSED_TIME);float dt=(now-lastTime)/1000.f;lastTime=now;dt=clampf(dt,0,.04f);
    update(dt);glutPostRedisplay();glutTimerFunc(16,timer,0);
}
void keyboard(unsigned char k,int,int){
    if(screen==REGISTER_SCREEN||screen==LOGIN_SCREEN){
        bool reg=screen==REGISTER_SCREEN;
        if(k==27){screen=MENU;authMessage.clear();return;}
        int fields=reg?3:2;
        if(k==9){authField=(authField+1)%fields;return;}
        if(k==13){
            if(reg){if(registerAccount()){screen=LOGIN_SCREEN;authField=0;}}
            else loginAccount();
            return;
        }
        std::string* target=nullptr;
        if(reg){if(authField==0)target=&authUsername;else if(authField==1)target=&authEmail;else target=&authPassword;}
        else{if(authField==0)target=&loginIdentifier;else target=&loginPassword;}
        if(k==8){if(target&&!target->empty())target->pop_back();return;}
        if(k>=32&&k<=126&&target&&target->size()<64){target->push_back((char)k);authMessage.clear();}
        return;
    }
    if(k==27){screen=MENU;return;}
    if(screen==MENU){
        if(k==13){if(guestMode&&currentUserId<0)playerName="Guest";resetGame();screen=PLAYING;}
        if(k=='1')difficulty=0;
        if(k=='2')difficulty=1;
        if(k=='3')difficulty=2;
        if(k=='l'||k=='L')screen=LEADERBOARD;
        if(k=='g'||k=='G')screen=GRAPHICS_LAB;
        if(k=='r'||k=='R'){screen=REGISTER_SCREEN;authField=0;authMessage.clear();}
        if(k=='i'||k=='I'){screen=LOGIN_SCREEN;authField=0;authMessage.clear();}
        if(k=='p'||k=='P')screen=PROFILE_SCREEN;
        if(k=='o'||k=='O')logoutAccount();
    }else if(screen==PLAYING){keys[k]=true;if(k=='p'||k=='P')screen=PAUSED;}
    else if(screen==PAUSED){if(k=='p'||k=='P')screen=PLAYING;}
    else if(screen==GAME_OVER&&k==13){resetGame();screen=PLAYING;}
}
void keyboardUp(unsigned char k,int,int){keys[k]=false;}
void specialDown(int k,int,int){if(k<256)specialKeys[k]=true;}
void specialUp(int k,int,int){if(k<256)specialKeys[k]=false;}
void initGL(){
    glClearColor(.01f,.02f,.07f,1);glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);glHint(GL_LINE_SMOOTH_HINT,GL_NICEST);
}
int main(int argc,char**argv){
    srand((unsigned)time(nullptr));initDB();initStars();
    glutInit(&argc,argv);glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGBA);glutInitWindowSize(W,H);glutInitWindowPosition(80,50);
    glutCreateWindow("PIXELWAR | Galactic Defense Initiative");
    initGL();lastTime=glutGet(GLUT_ELAPSED_TIME);
    glutDisplayFunc(display);glutKeyboardFunc(keyboard);glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(specialDown);glutSpecialUpFunc(specialUp);glutTimerFunc(16,timer,0);
    glutMainLoop();if(db)sqlite3_close(db);return 0;
}
