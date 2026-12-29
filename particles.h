
////////////////////////////////////////////////////////////////
/// MAKE AND DRAW PARTICLES
////////////////////////////////////////////////////////////////

struct Particles { float x; float y; float z; float w; };
struct Particles particles[64];

float randf(){
  return (float)rand()/(float)(RAND_MAX);
}

void init_particles(){
  for(int i=0;i<64;i++){
    particles[i].x = randf()*128.f;
    particles[i].y = randf()*64.f;
    particles[i].z = randf()*235.f+5.f;
    particles[i].w = 1.f+randf()*63.f;
  }
}

void draw_particles(int tt){
  float t = (float)(tt&131071)/10000.f;
  float ox = cosf(t)-t/3.f;
  float oy = sinf(t)+t/3.f;
  for(int i=0;i<64;i++){
    struct Particles *p = &particles[i];
    float x = fmodf(fmodf( p->x + ox*p->z, 128.0f)+128.0f,128.0f);
    float y = fmodf(fmodf( p->y + oy*p->z,  32.0f)+ 32.0f, 32.0f);
    float xd = x-floor(x), xs = 1-xd;
    float yd = y-floor(y), ys = 1-yd;
    float c00 = xs*ys;
    float c10 = xd*ys;
    float c01 = xs*yd;
    float c11 = xd*yd;
    float col = p->x*p->y+t*p->z;
    pixel((int)x+0,(int)y+0,hueRG((int)(p->w*c00*c00),(int)col));
    pixel((int)x+1,(int)y+0,hueRG((int)(p->w*c10*c10),(int)col));
    pixel((int)x+0,(int)y+1,hueRG((int)(p->w*c01*c01),(int)col));
    pixel((int)x+1,(int)y+1,hueRG((int)(p->w*c11*c11),(int)col));
  }
}

//////////////////////////////////////////