#pragma once
#include "../Native/ashen.h"
#include <OpenGL/gl3.h>
#include <random>
string readFile(string p){ifstream in(p);if(!in){fprintf(stderr,"Missing %s\n",p.c_str());exit(1);}return {istreambuf_iterator<char>(in),{}};}
GLuint program(string vs,string fs){
 GLuint pr=glCreateProgram();char log[8192];GLint ok;
 for(int k:{0,1}){GLuint s=glCreateShader(k?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);
 const char* data=(k?fs:vs).c_str();glShaderSource(s,1,&data,nullptr);glCompileShader(s);
 glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){glGetShaderInfoLog(s,sizeof log,0,log);fprintf(stderr,"%s\n",log);exit(2);}glAttachShader(pr,s);glDeleteShader(s);}
 glLinkProgram(pr);glGetProgramiv(pr,GL_LINK_STATUS,&ok);if(!ok){glGetProgramInfoLog(pr,sizeof log,0,log);fprintf(stderr,"%s\n",log);exit(3);}return pr;
}
GLuint tex(int w,int h,GLenum format,bool shadow=false,void* data=nullptr){
 GLuint i;glGenTextures(1,&i);glBindTexture(GL_TEXTURE_2D,i);
 bool depth=format==GL_DEPTH_COMPONENT24;
 glTexImage2D(GL_TEXTURE_2D,0,format,w,h,0,depth?GL_DEPTH_COMPONENT:GL_RGBA,depth?GL_UNSIGNED_INT:GL_UNSIGNED_BYTE,data);
 for(GLenum k:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_2D,k,depth&&!shadow?GL_NEAREST:GL_LINEAR);
 for(GLenum k:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,k,GL_CLAMP_TO_EDGE);
 if(shadow)glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
 return i;
}
struct Buffer{
 GLuint fbo,color=0,depth;int w,h;
 void init(int width,int height,bool shadow=false){
 w=width;h=height;
 glGenFramebuffers(1,&fbo);bind();depth=tex(w,h,GL_DEPTH_COMPONENT24,shadow);
 glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depth,0);
 if(!shadow){color=tex(w,h,GL_RGBA16F);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);}
 else{glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);}
 assert(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);}
 void resize(int width,int height){
  if(width==w&&height==h)return;
  glDeleteFramebuffers(1,&fbo);glDeleteTextures(1,&color);glDeleteTextures(1,&depth);
  init(width,height);
 }
 void bind(){glBindFramebuffer(GL_FRAMEBUFFER,fbo);glViewport(0,0,w,h);}
};
struct Mesh{
 GLuint vao,buf;int count;
 void init(){glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(1,&buf);glBindBuffer(GL_ARRAY_BUFFER,buf);
 for(int i=0;i<4;i++){glEnableVertexAttribArray(i);glVertexAttribPointer(i,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)(i*sizeof(V4)));}}
 void upload(Scene& s,bool fixed=false){count=int(s.v.size());glBindBuffer(GL_ARRAY_BUFFER,buf);glBufferData(GL_ARRAY_BUFFER,sizeof(Vertex)*count,s.v.data(),fixed?GL_STATIC_DRAW:GL_STREAM_DRAW);s.v.clear();}
 void draw(){glBindVertexArray(vao);glDrawArrays(GL_TRIANGLES,0,count);}
};
struct Live{
 GLuint world,depthOnly,post,pr,hud,grain;Buffer shadow,mirror,frame,rear;bool rearOn=false,physicalHands=false;V rearEye=O,rearFw=Y;Mesh base,moving,arms;Scene scene;
 int w,h;
 void init(int width,int height,string shader){
 w=width;h=height;sc=&scene;
 world=program(readFile("LiveEngine/world.vert"),readFile(shader));
 depthOnly=program(readFile("LiveEngine/world.vert"),"#version 410\nvoid main(){}");
 post=program("#version 410\nvoid main(){gl_Position=vec4(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.,0,1);}",readFile("LiveEngine/post.frag"));
 shadow.init(4096,4096,true);rear.init(480,270);mirror.init(w/2,h/2);frame.init(w,h);
 base.init();moving.init();arms.init();
 hud=tex(w,h,GL_RGBA8);mt19937 rand(42);vector<unsigned> pixels(256*256);for(auto& i:pixels)i=rand();
 grain=tex(256,256,GL_RGBA8,false,pixels.data());
 for(GLenum k:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T})glTexParameteri(GL_TEXTURE_2D,k,GL_REPEAT);
 glGenerateMipmap(GL_TEXTURE_2D);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
 }
 void resize(int width,int height){
  if(width==w&&height==h)return;
  w=width;h=height;
  frame.resize(w,h);mirror.resize(max(1,w/2),max(1,h/2));
  glDeleteTextures(1,&hud);hud=tex(w,h,GL_RGBA8);
  glBindFramebuffer(GL_FRAMEBUFFER,0);
 }
 GLint loc(const char* k){return glGetUniformLocation(pr,k);}
 void i(const char* k,int v){glUniform1i(loc(k),v);}
 void f(const char* k,float v){glUniform1f(loc(k),v);}
 void vec(const char* k,V v){glUniform3f(loc(k),v.x,v.y,v.z);}
 void bind(const char*k,int unit,GLuint id){glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,id);i(k,unit);}
 void use(GLuint p){glUseProgram(pr=p);glUniform2f(loc("size"),w,h);f("tm",T);}
 void render(V e,V r,V fw,float lens,V sun,int width,int height){
 use(world);vec("sun",sun);f("lens",lens);f("aspect",float(w)/h);glEnable(GL_DEPTH_TEST);
 bind("grain",2,grain);bind("mirror",1,grain);bind("depthMap",0,0);
 for(int pass:{1,2,0}){
 if(pass==1){use(depthOnly);vec("sun",sun);}else use(world);
 i("pass",pass);
 (pass==1?shadow:pass==2?mirror:frame).bind();
 glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 V flip={1,1,pass==2?-1.f:1.f};vec("eye",e*flip);vec("rt",r*flip);vec("fw",fw*flip);vec("up",crossv(r,fw)*flip*flip.z);
 if(pass!=1)bind("depthMap",0,shadow.depth);
 if(!pass)bind("mirror",1,mirror.color);
 base.draw();moving.draw();if(!pass&&arms.count){glDepthRange(0,physicalHands?1:.82);arms.draw();glDepthRange(0,1);}
 }
 if(rearOn){
 rear.bind();glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 V side=unit(crossv(rearFw,Z));
 vec("eye",rearEye);vec("fw",rearFw);vec("rt",-side);vec("up",crossv(side,rearFw));
 f("aspect",float(rear.w)/rear.h);f("lens",.92);glUniform2f(loc("size"),rear.w,rear.h);
 base.draw();moving.draw();}
 glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,width,height);glDisable(GL_DEPTH_TEST);
 use(post);glUniform2f(loc("size"),width,height);
 bind("inset",4,rear.color);i("rearOn",rearOn);bind("frame",0,frame.color);bind("depthTex",1,frame.depth);bind("ui",2,hud);
 glDrawArrays(GL_TRIANGLES,0,3);
 }
};
