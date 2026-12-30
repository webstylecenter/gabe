// Run from the project root. Export the actual C++ layout, including the sampled tunnel paths.
#include "../Source/Gale/Jungle.h"
#include <iostream>
#include <iomanip>
int main(){
 auto c=Gale::jungleCourse();
 std::cout<<std::setprecision(12);
 auto emit=[](std::string t,double x,double y,double w=0,double h=0,double a=0,double b=0,double u=0,double v=0){
  std::cout<<t<<" "<<x<<" "<<y<<" "<<w<<" "<<h<<" "<<a<<" "<<b<<" "<<u<<" "<<v<<"\n";
 };
 emit("end",c.finish,0,c.beacon,c.second);
 for(auto p:c.profile) emit("ground",p.x,p.z);
 for(auto p:c.trail) emit("ring",p.x,p.z);
 for(auto p:c.vines) emit("vine",p.left,p.a,p.right-p.left,p.b-p.a);
 for(auto p:c.posts) emit("post",p.x,p.z);
 for(auto p:c.spikes) emit("spike",p.x,p.z-16);
 for(auto p:c.falls) emit("fall",p.x,p.top,p.width);
 for(auto p:c.loops) emit("loop",p.x,p.elevation,p.radius,0,1);
 for(auto p:c.swings) emit("swing",p.x,p.z);
 for(auto p:c.switches) emit("switch",p.x,p.z);
 for(auto p:c.largeRings) emit("mega",p.x,p.z);
 for(size_t i=0;i<c.pads.size();++i) emit("spring",c.pads[i],c.springZ[i],0,0,c.springPower[i]);
 for(size_t i=0;i<c.boxes.size();++i) emit("tv",c.boxes[i].x,c.boxes[i].z,0,0,c.prizes[i],int(i)==c.springMonitor);
 for(size_t i=0;i<c.guards.size();++i) emit("bot",c.guards[i],c.foes[i].z,96,0,int(c.foes[i].kind),0,1,c.foes[i].direction);
 for(auto d:c.decks) emit("deck",d.left,d.a,d.right-d.left,d.b-d.a,d.type,d.radius);
 for(size_t i=0;i<c.passages.size();++i) {
  auto& p=c.passages[i];
  for(auto q:p.line) emit("path",q.x,q.z,i,p.spiral);
 }
}
