#pragma once
#include "Sunbreak.h"
#include <cstdint>
#include <random>

// Right-handed modelling coordinates. X = travel, Y = distance from viewer, Z = up.
// Colours are packed sRGB; R/M/E are roughness, metalness and emission strength.
namespace Gale::Art
{
struct Vec
{
    double x=0,y=0,z=0;
    Vec operator+(Vec p) const { return {x+p.x,y+p.y,z+p.z}; }
    Vec operator-(Vec p) const { return {x-p.x,y-p.y,z-p.z}; }
    Vec operator*(double k) const { return {x*k,y*k,z*k}; }
    double dot(Vec p) const {return x*p.x+y*p.y+z*p.z;}
    Vec cross(Vec p) const {return {y*p.z-z*p.y,z*p.x-x*p.z,x*p.y-y*p.x};}
    Vec unit() const { return *this*(1/std::sqrt(std::max(dot(*this),1e-16))); }
};
constexpr Vec up{0,0,1},front{0,-1,0},right{1,0,0};
inline Vec radial(double a) { return {std::cos(a),std::sin(a),0}; }
inline Vec spoke(double a) { return {std::sin(a),0,-std::cos(a)}; }
struct Paint
{
    uint32_t rgb;
    double rough=.68,metal=0,glow=0;
    Paint tint(double k) const
    {
        auto channel=[&](int bit){ return uint32_t(std::clamp(k*((rgb>>bit)&255),0.,255.))<<bit; };
        return {channel(16)|channel(8)|channel(0),rough,metal,glow};
    }
};
constexpr Paint carbon{0x142638,.32,.5},steel{0x436379,.29,.68},ivory{0xfff1cc,.26,.12},
    copper{0xff721d,.27,.39},mint{0x51ffe0,.23,.09,2.1},red{0xff3049,.24,.1,2.4},
    gold{0xffb620,.19,.82,.36},core{0xffed94,.18,.4,1.3},black{0x071325,.16,.34},
    chalk{0xfff9e9,.45},jade{0x346337,.78},bark{0x634535,.91},leaf{0x87a83d,.71},
    coral{0xe34835,.48},lagoon{0x087889,.115,0,0},foam{0xb6dcd9,.38,0,.035},
    alloy{0x93a2a3,.27,.87},rubber{0x1b2024,.46},bronze{0xbe6929,.34,.78};
struct Vertex { Vec p,n; Paint paint; double u=0,v=0; };
struct Mesh
{
    std::vector<Vertex> vertices;
    std::vector<int> indices;
    bool mapped=false;
    // Palm shader attributes: trunk displacement weight, phase, distance from crown.
    std::vector<Vec> wind;
    int vertex(Vec p,Vec n,Paint c)
    {
        vertices.push_back({p,n,c});
        return int(vertices.size())-1;
    }
    void tri(int a,int b,int c)
    {
        indices.push_back(a); indices.push_back(b); indices.push_back(c);
    }
    void quad(Vec a,Vec b,Vec c,Vec d,Paint m)
    {
        Vec n=(b-a).cross(d-a).unit();
        int i=vertex(a,n,m);
        vertex(b,n,m); vertex(c,n,m);
        tri(i,i+1,i+2);
        if((d-c).dot(d-c)>1e-12)
        {
            vertex(d,n,m);
            tri(i,i+2,i+3);
        }
    }
    // Local right-handed half-axes.
    void block(Vec p,Vec u,Vec v,Vec w,Paint m)
    {
        if(u.cross(v).dot(w)<0) v=v*(-1);
        for(int i=0;i<3;++i)
        {
            quad(p-u-v+w,p+u-v+w,p+u+v+w,p-u+v+w,m);
            quad(p-u+v-w,p+u+v-w,p+u-v-w,p-u-v-w,m);
            auto t=u; u=v; v=w; w=t;
        }
    }
    void box(Vec p,Vec s,Paint m) { block(p,right*(s.x*.5),front*(-s.y*.5),up*(s.z*.5),m); }
    void beam(Vec a,Vec b,double depth,double width,Paint m)
    {
        block((a+b)*.5,(b-a)*.5,front*(depth*.5),(b-a).cross(front).unit()*(width*.5),m);
    }
    void tube(Vec a,Vec b,double r,double top,Paint m,int count=10,bool flat=false)
    {
        Vec axis=(b-a).unit();
        Vec u=axis.cross(std::abs(axis.z)>.8 ? right : up).unit(),v=axis.cross(u);
        double slope=(r-top)/std::sqrt(std::max(1e-9,(b-a).dot(b-a)));
        int low=vertex(a,axis*(-1),m),high=vertex(b,axis,m);
        int start=int(vertices.size());
        for(int i=0;i<=count;++i)
        {
            double t=tau*i/count;
            Vec dir=u*std::cos(t)+v*std::sin(t);
            Vec n=(dir+axis*slope).unit();
            vertex(a+dir*r,n,m); vertex(b+dir*top,n,m);
            vertex(a+dir*r,axis*(-1),m); vertex(b+dir*top,axis,m);
        }
        for(int i=0;i<count;++i)
        {
            int k=start+4*i;
            if(flat) quad(vertices[k].p,vertices[k+4].p,vertices[k+5].p,vertices[k+1].p,m);
            else {tri(k,k+4,k+1);tri(k+1,k+4,k+5);}
            tri(low,k+6,k+2); tri(high,k+3,k+7);
        }
    }
    void oval(Vec p,Vec size,Paint m,int seg=10,int rows=6)
    {
        int begin=int(vertices.size());
        for(int i=0;i<=rows;++i)
        {
            double el=(double(i)/rows-.5)*tau*.5;
            for(int j=0;j<seg;++j)
            {
                Vec d=radial(j*tau/seg)*std::cos(el)+up*std::sin(el);
                vertex(p+Vec{size.x*d.x,size.y*d.y,size.z*d.z},
                       Vec{d.x/size.x,d.y/size.y,d.z/size.z}.unit(),m);
            }
        }
        for(int i=0;i<rows;++i)
            for(int j=0;j<seg;++j)
            {
                int a=begin+i*seg+j,b=begin+i*seg+(j+1)%seg;
                if(i>0) tri(a,b,a+seg);
                if(i+1<rows) tri(a+seg,b,b+seg);
            }
    }
    // Torus in the gameplay plane. Normal is continuous across the seam.
    void rim(Vec p,double radius,double thick,Paint m,int steps=40,int sides=8)
    {
        int k=int(vertices.size());
        for(int i=0;i<steps;++i)
        {
            Vec d=spoke(tau*i/steps);
            for(int j=0;j<sides;++j)
            {
                double a=tau*j/sides;
                Vec n=d*std::cos(a)+front*std::sin(a);
                vertex(p+d*radius+n*thick,n,m);
            }
        }
        for(int i=0;i<steps;++i)
            for(int j=0;j<sides;++j)
            {
                int a=k+i*sides,b=k+((i+1)%steps)*sides,q=(j+1)%sides;
                tri(a+j,b+j,a+q); tri(a+q,b+j,b+q);
            }
    }
};

inline Mesh token()
{
    Mesh m;
    m.rim({},8,1.7,gold,32,8);
    m.rim({0,-1.34,0},7.58,.32,core,32,5);
    return m;
}

// The pilot's centre is 17 units above the contact patch.
inline Mesh courier()
{
    Mesh m;
    m.oval({0,0,1},{11,8,7.6},copper,24,12);
    m.oval({-1,0,4},{9,7,5},carbon,20,10);
    for(double side:{-1.,1.})
    {
        Vec y{0,side,0};
        m.tube(y*7-up*7,y*10-up*7,4.3,3.8,ivory,18);
        m.tube(y*10-up*7,y*10.4-up*7,2.7,2.7,black,16);
        m.tube(y*10.4-up*7,y*10.7-up*7,1.2,1.2,mint,16);
        m.tube(y*9-up*7,y*8+Vec{-5,0,2},1.6,2.4,ivory);
        m.oval(y*7+Vec{-5,0,2},{4,3.4,4},copper);
        m.tube(y*8+Vec{-10,0,14},y*8+Vec{-16,0,22},2.1,.85,carbon);
        m.oval(y*8+Vec{-16,0,22},{1.4,1.4,1.4},mint);
    }
    m.oval({-1,0,12},{14.2,11.6,10.6},ivory,36,22);
    m.oval({4.3,0,11.7},{11.7,11.7,8.35},carbon,36,18);
    m.oval({5,0,11.7},{11.45,11.8,7.5},black,36,18);
    for(double side:{-1.,1.})
    {
        m.oval({9,side*10.9,12.4},{1.6,1.1,3.3},mint,16,10);
        m.oval({-7,side*9.5,11},{5.4,2.45,5.4},copper,20,12);
        Vec hub{-7,side*12,11},out{0,side,0};
        m.rim(hub,3.8,.48,alloy,32,8);
        m.tube(hub,hub+out*.52,3.45,3.1,carbon,32);
        m.rim(hub+out*.55,2.4,.23,bronze,32,8);
        m.oval(hub+out*.5,{1.45,.39,1.45},mint,20,10);
        for(int i=0;i<6;++i)
        {
            Vec bolt=hub+spoke(i*tau/6)*3.8;
            m.tube(bolt+out*.31,bolt+out*.63,.32,.28,black,6,true);
        }
        for(int i=0;i<4;++i)
        {
            Vec vent{-11.+i*1.38,side*7.9,17.-i*.24};
            m.beam(vent,vent+Vec{1.1,side*.6,1.55},.75,.65,carbon);
        }
        Vec pivot=out*10.45-up*7;
        m.rim(pivot,2.95,.32,alloy,30,7);
        m.tube(pivot-right*2,pivot+Vec{-5,0,8},.74,.74,alloy,12);
        m.tube(pivot+Vec{-5,0,8},pivot+Vec{-6,0,10},1.15,1.15,bronze,12);
    }
    m.oval({-4,0,21.1},{6,2.7,2.05},copper);
    m.beam({-8,0,4},{-20,0,.7},5,3.3,coral);
    m.beam({-20,0,.7},{-30,0,4},4,2.3,coral);
    m.beam({-12,0,2},{-24,0,-3},3,2,coral);
    return m;
}

inline Mesh tyre(bool shell)
{
    Mesh m;
    double r=shell ? 17 : 10;
    m.rim({},r*.73,r*.265,rubber,64,16);
    if(!shell)
        for(int j=0;j<40;++j)
        {
            Vec d=spoke(tau*j/40);
            m.block(d*r*.985,d*.19,front*1.27,d.cross(front)*.52,rubber.tint(1.34));
        }
    for(double side:{-1.,1.})
    {
        Vec face{0,side*r*.21,0};
        m.rim(face,r*.71,r*.067,shell ? copper : alloy,48,9);
        m.rim(face,r*.61,r*.037,mint,32,6);
        for(int j=0;j<6;++j)
        {
            double a=tau*j/6;
            m.beam(face+spoke(a)*r*.19,face+spoke(a+.33)*r*.59,r*.16,r*.14,ivory);
        }
    }
    m.oval({},{r*.34,r*.54,r*.34},carbon,20,12);
    if(shell)
    {
        m.oval({},{r*.59,r*.42,r*.59},copper,24,14);
        m.oval({},{r*.26,r*.57,r*.26},mint);
        for(int j=0;j<12;++j)
        {
            Vec d=spoke(tau*j/12);
            m.block(d*r*.935,d*.97,front*3.1,d.cross(front)*2.1,copper);
        }
    }
    return m;
}

inline Mesh sentinel()
{
    Mesh m;
    m.oval({},{16,9,10},carbon,22,12);
    m.oval({0,-5,1},{14,6,6},black);
    m.oval({0,-10,1},{9,1.9,1.9},red,16,8);
    for(int s:{-1,1})
    {
        Vec q=right*(s*17);
        m.tube(q-up*6,q+up*6,5.2,7.3,coral,8,true);
        m.tube(q-up*7,q-up*5,4,4,carbon);
        m.tube(q-up*8,q-up*7,2,4,red);
        m.beam(q+up*4,q+Vec{10.*s,0,14},4,3,steel);
        m.beam(q-up*3,q+Vec{7.*s,0,-11},3,2,ivory);
        m.oval(q+Vec{0,-7,4},{1.6,1.3,1.6},core);
    }
    m.tube({0,0,8},{0,0,14},3,1,coral,8);
    return m;
}

struct Garden
{
    Mesh m;
    std::mt19937 engine;
    int season;
    explicit Garden(unsigned seed,int climate=0) : engine(seed),season(climate) { trunks.mapped=fronds.mapped=peaks.mapped=true; }
    double randIn(double a,double b) { return a+(b-a)*engine()/engine.max(); }
    // Bark and fronds use their own UVs and shading models.
    Mesh trunks,fronds,peaks;
    // Broadleaf branches and snow-laden conifers share the course's tree anchors.
    void tree(Vec base,double h)
    {
        if(season<2) { palm(base,h); return; }
        Vec top=base+up*h;
        m.tube(base,top,h*.037,h*.008,bark,14);
        if(season==3)
        {
            for(int tier=0;tier<16;++tier)
            {
                double t=tier/15.,length=h*(.25-.212*t);
                Vec p=base+up*h*(.21+.811*t);
                for(int j=0;j<8;++j)
                {
                    Vec d=radial(j*2.4+tier*1.17);
                    Vec side=d.cross(up);
                    Vec reach=d*(length*randIn(.72,1.22))-up*length*randIn(.25,.55);
                    Paint needles=Paint{0x144438}.tint(randIn(.68,1.3));
                    Paint snow=Paint{0xdfedff,.84}.tint(randIn(.82,1.));
                    for(int step=0;step<6;++step)
                    {
                        double u=step/6.;
                        Vec a=p+reach*u+up*(length*.23*u*(1-u));
                        Vec b=a+reach*.22;
                        for(double sign:{-1.,1.})
                        {
                            Vec twig=side*(sign*length*(1.-u)*randIn(.15,.38))+reach*.24;
                            Vec point=a+twig-up*(length*randIn(.08,.27));
                            m.quad(a,b,point+reach*.04,point,needles);
                            if(randIn(0,1)<.83)
                                m.quad(a+up*1.3,b+up*1.25,point+reach*.04+up*.5,point+up*.5,snow);
                        }
                    }
                }
            }
            return;
        }
        constexpr Paint colors[]={{0xb73d18},{0xfca429},{0x992412},{0xd56d19}};
        int hue=int(engine()%4);
        for(int j=0;j<17;++j)
        {
            double t=j/17.,w=h*randIn(.094,.164);
            Vec dir=radial(2.4*j);
            Vec root=base+up*h*(.3+t*.52);
            Vec end=root+dir*h*(.26-.17*t)+up*h*randIn(.17,.28);
            m.tube(root,end,h*.014,h*.004,bark,6);
            Paint shade=colors[(hue+(j%4==0))%4];
            for(int k=0;k<6;++k)
            {
                Vec center=end+radial(k*2.4)*w*.68+up*w*randIn(-.51,.64);
                for(int n=0;n<6;++n)
                {
                    Vec a=center+radial(n*2.4)*w*.36+up*w*randIn(-.46,.48);
                    Vec span=radial(n*2.4+.41)*w*randIn(.58,.93);
                    Vec lift=(up+radial(n*2.4+1.98)*randIn(-.83,.83))*w*.68;
                    int first=int(fronds.vertices.size());
                    fronds.quad(a-span-lift,a+span-lift,a+span+lift,a-span+lift,shade.tint(randIn(.76,1.12)));
                    fronds.vertices[first+1].u=fronds.vertices[first+2].u=1.;
                    fronds.vertices[first+2].v=fronds.vertices[first+3].v=1.;
                }
            }
        }
    }

    void precipitation()
    {
        m.mapped=true;
        const int count=season==1 ? 19000 : season==3 ? 6200 : 720;
        for(int j=0;j<count;++j)
        {
            Vec p{randIn(-1175,1175),randIn(-205,1170),randIn(-585,585)};
            Paint id{0xffffff,.5,randIn(0,1),randIn(0,1)};
            int k=int(m.vertices.size());
            // Thin base geometry is expanded by the weather vertex shader.
            m.quad(p-right*.03-up*.03,p+right*.03-up*.03,p+right*.03+up*.03,p-right*.03+up*.03,id);
            m.vertices[k+1].u=m.vertices[k+2].u=1;
            m.vertices[k+2].v=m.vertices[k+3].v=1;
        }
    }

    void lightning()
    {
        Vec p{-145,0,810};
        for(int j=0;j<44;++j)
        {
            Vec q=p+Vec{randIn(-36,46),0,-31};
            m.beam(p,q,3,randIn(2.5,5.4),chalk);
            if(j%5==1)
            {
                Vec tip=p;
                for(int k=0;k<7;++k)
                {
                    Vec next=tip+Vec{(j%2?1.:-1.)*randIn(-8,45),0,-randIn(12,39)};
                    m.beam(tip,next,1,2.4-.31*k,chalk);
                    tip=next;
                }
            }
            p=q;
        }
    }

    void palm(Vec base,double h,bool cache=false)
    {
        const double lean=cache ? 0. : season==1 ? randIn(-.33,-.18) : randIn(-.28,.28),bend=randIn(-.12,.12);
        auto trunk=[&](double t){return base+Vec{h*(lean*t*t+bend*std::sin(t*3.14)),h*.05*t*t,h*t};};
        constexpr int sides=20;
        for(int i=0;i<=52;++i)
        {
            double t=i/52.;
            Vec axis=(trunk(t+.001)-trunk(t-.001)).unit();
            Vec u=axis.cross(front).unit(),v=axis.cross(u);
            double radius=h*(.039-.016*t+.019*std::exp(-t*18))*(1+.029*std::sin(119*t));
            for(int j=0;j<=sides;++j)
            {
                double a=tau*j/sides;
                Vec n=u*std::cos(a)+v*std::sin(a);
                int k=trunks.vertex(trunk(t)+n*(radius*(1+.026*std::cos(5*a+3*t))),n,bark);
                trunks.vertices[k].u=double(j)/sides;
                trunks.vertices[k].v=-t*4.8;
                trunks.wind.push_back({h*t*t,base.x*.013+base.y*.019,0});
                if(i && j) {
                    int q=k-sides-2;
                    trunks.tri(q,q+1,k); trunks.tri(q,k,k-1);
                }
            }
        }
        Vec p=trunk(1);
        if(cache) p.y-=10;
        auto first=fronds.vertices.size();
        for(int j=0;j<17;++j)
        {
            double age=j/16.,angle=j*2.39996+lean;
            Vec dir=radial(angle),span=dir.cross(up);
            double length=h*randIn(.43,.58)*(.57+.43*std::sin(.3+age*2.5));
            double rise=h*(.43-.36*age)*randIn(.82,1.18),fall=h*(.07+.28*age)*randIn(.78,1.24);
            auto rachis=[&](double t){
                return p+dir*(length*t)+up*(rise*t-(fall+rise*.35)*t*t)+span*(.06*length*t*t);
            };
            Paint green=Paint{age<.28 ? 0x94c738u : age<.82 ? 0x529524u : 0x658327u,.53}.tint(randIn(.8,1.15));
            for(int i=0;i<34;++i)
            {
                double t=i/34.;
                Vec a=rachis(t),b=rachis(t+1./34.);
                Vec rib=span*((1.1-t)*h*.005);
                fronds.quad(a-rib,a+rib,b+rib,b-rib,green.tint(1.24));
                if(i<3) continue;
                for(double side:{-1.,1.})
                {
                    double w=h*(.015+.092*std::sin(t*tau*.5))*randIn(.78,1.18);
                    Vec origin=a+(b-a)*randIn(.05,.4);
                    Vec reach=(span*side+dir*(.31+.5*t)-up*(.17+.54*age))*w;
                    Vec edge=(b-a)*randIn(.32,.68);
                    Paint shade=green.tint(randIn(.84,1.15));
                    // Three tapered segments with continuous normals and a central vein.
                    for(int step=0;step<=3;++step)
                    {
                        double f=step/3.;
                        Vec center=origin+reach*f-up*(w*.43*f*f);
                        Vec n=edge.cross(reach-up*(w*.86*f)).unit()*(-side);
                        Vec halfWidth=edge*(1-.98*f*f);
                        for(int k=0;k<2;++k)
                        {
                            int index=fronds.vertex(center+halfWidth*(k?1.:-1.),n,shade);
                            fronds.vertices[index].u=k;
                            fronds.vertices[index].v=f;
                        }
                        if(step) {
                            int q=int(fronds.vertices.size())-4;
                            if(side<0) {fronds.tri(q,q+1,q+3);fronds.tri(q,q+3,q+2);}
                            else {fronds.tri(q,q+3,q+1);fronds.tri(q,q+2,q+3);}
                        }
                    }
                }
            }
        }
        for(int j=0;j<6;++j)
            fronds.oval(p+radial(j*2.4)*h*.035-up*(h*randIn(.015,.047)),{4.5,4.5,6},Paint{0x867337},12,8);
        for(auto i=first;i<fronds.vertices.size();++i)
        {
            Vec offset=fronds.vertices[i].p-p;
            fronds.wind.push_back({h,base.x*.013+base.y*.019,offset.dot(offset)/h});
        }
    }

    // Short, wind-combed blades along the viewer-facing turf edge.
    void springVerge(Vec base,double slope){
        for(int i=0;i<10;++i){
            double offset=randIn(0,4);
            Vec foot=base+Vec{offset,randIn(-2,3),slope*offset-1.6};
            double h=randIn(3,9)*(.84+.26*std::sin(foot.x*.119));
            Vec tip=foot+Vec{randIn(-2.2,3.8)+h*.17,randIn(-1,1),h};
            Vec width=right*randIn(.3,.96);
            Vec bend=(foot+tip)*.5+up*.9;
            Paint color=Paint{0x86c632,.9,0,.045}.tint(randIn(.57,1.14));
            m.quad(foot-width,foot+width,bend+width*.62,bend-width*.62,color);
            m.quad(bend-width*.62,bend+width*.62,tip,tip,color.tint(1.13));
        }
    }

    // Small groups break up the grass line without obscuring collectibles.
    void springFlowers(Vec root,double scale){
        constexpr Paint leaves[]={{0x3e9b38},{0x8fcb32},{0x69ae32},{0x2d792f}};
        constexpr Paint petals[]={{0xfffcde,.8,0,.22},{0xffc510,.72,0,.21},
            {0xff825e,.8,0,.15},{0xb897ff,.8,0,.2},{0xffeff8,.8,0,.22}};
        Paint petal=petals[engine()%5];
        for(int i=0;i<19;++i){
            Vec p=root+Vec{randIn(-8,8),randIn(-4,4),0}*scale;
            Vec d=radial(randIn(0,tau));
            Vec tip=p+(d*randIn(2,7)+up*randIn(4,13))*scale;
            Vec middle=(p+tip)*.5+up*(2*scale);
            Vec side=d.cross(up)*randIn(.4,1.3)*scale;
            m.quad(p,middle+side,tip,middle-side,leaves[engine()%4]);
        }
        int count=2+engine()%4;
        for(int i=0;i<count;++i){
            double h=randIn(10,23)*scale;
            Vec p=root+Vec{randIn(-7,7),randIn(-3,3),0}*scale;
            Vec top=p+Vec{randIn(-4,4)*scale,0,h};
            m.quad(p-right*.34,p+right*.34,top+right*.23,top-right*.23,leaves[0]);
            double a=randIn(-.65,.65);
            Vec across=right*std::cos(a)+front*std::sin(a);
            Vec vertical=up*.89-front*.45;
            double size=randIn(1.7,3.8)*scale;
            for(int j=0;j<7;++j){
                double t=tau*j/7+a;
                Vec d=across*std::cos(t)+vertical*std::sin(t);
                Vec side=(across*std::sin(t)-vertical*std::cos(t))*(size*.275);
                Vec mid=top+d*(size*.63);
                m.quad(top,mid+side,top+d*size+front*(size*.17),mid-side,petal);
            }
            m.oval(top+front*.45,{size*.32,size*.25,size*.32},Paint{0xffae0b,.7,0,.18},6,3);
        }
    }

    void bloom(Vec p,double h)
    {
        for(int j=0;j<8;++j)
        {
            Vec d=radial(j*2.4),side=d.cross(up)*3;
            Vec tip=p+(d+up*randIn(.3,1.2))*h*.6;
            Vec mid=p+(tip-p)*.51+up*h*.17;
            m.quad(p,mid+side,tip,mid-side,j%2 ? leaf : jade);
        }
        m.tube(p,p+up*h,1,.6,jade,5);
        p=p+up*h;
        Paint petals=randIn(0,1)<.45 ? Paint{0xffcd28} : Paint{0xff5b35};
        for(int j=0;j<7;++j)
            m.oval(p+spoke(tau*j/7)*5,{3.4,1.8,3.4},petals,6,4);
        m.oval(p+front*2,{4,2.1,4},bark,7,4);
    }

    // Sample by absolute position so neighbouring chunks share every seam.
    static Vec bankEdge(Vec surface,int layer)
    {
        double x=surface.x;
        double ripple=std::sin(.035*x)+.55*std::sin(.114*x);
        switch(layer)
        {
            case 0: return surface;
            case 1: return surface+Vec{0,-2-ripple,-5+ripple};
            case 2: return surface+Vec{0,2,-9+2*ripple};
            case 3: return surface+Vec{0,3,-15+2*ripple+std::sin(.071*x)};
            default: return surface-up*44;
        }
    }

    void turf(const Course& map,int lo,int hi)
    {
        int stride=map.workshop?4:16;
        for(int x=lo;x<hi;x+=stride)
        {
            if(map.tubeFloor(x) || map.openSpan(x+stride*.5) || map.carved(x+stride*.5)) continue;
            Vec p{x*1.,-48,map.ground(x)},q{x+(map.workshop?4.:16.),-48,map.ground(map.workshop?std::nextafter(x+4.,double(x)):x+16.)};
            if(!map.hill() || std::abs(q.z-p.z)<=32)
                m.quad(p,q,q-front*103,p-front*103,leaf);
        }
    }

    // A projecting turf lip, shaded roots and exposed ochre soil.
    void coast(const Course& map,int lo,int hi)
    {
        int stride=map.workshop?4:16;
        for(int x=lo;x<hi;x+=stride)
        {
            if(map.tubeFloor(x) || map.openSpan(x+stride*.5) || map.carved(x+stride*.5)) continue;
            double a=map.ground(x),b=map.ground(map.workshop?std::nextafter(x+4.,double(x)):x+16.);
            Vec p{x*1.,-48,a},q{x+(map.workshop?4.:16.),-48,b};
            double shade=1+.07*std::sin(x*.048)+.04*std::sin(x*.017);
            constexpr Paint soil[]={{0x67ad25,.85},{0x315e1f,.93},{0x5c392a,.94},{0x946043,.86}};
            for(int i=0;i<4;++i)
                {
                    Paint top=map.scorched(x) ? Paint{0x603322} : season==3 ? Paint{0xe3f6ff,.83} : season==2 ? Paint{0xb65a1d} : soil[i];
                    m.quad(bankEdge(p,i+1),bankEdge(q,i+1),bankEdge(q,i),bankEdge(p,i),(i<2?top:soil[i]).tint(shade));
                }
            if(map.scorched(x) || (map.jungle && std::abs(x-6496)<200) || map.covered(x) || map.byFalls(x,78) || (map.hill() && std::abs(a-b)>32)) continue;
            bool cave=false;
            for(auto g:map.grottoes) if(x>=g.left-48 && x<=g.right+48) cave=true;
            if(cave) continue;
            if(map.meadow()){
                if(std::abs(a-b)<5) springVerge({double(x),-43,a},(b-a)/4);
                if(x%12==0 && randIn(0,1)<.68+.21*std::sin(x*.037)){
                    springFlowers({double(x),randIn(25,41),a-2},randIn(.55,1.16));
                }
                continue;
            }
            if(season<2 && x%112==0 && std::abs(x)>48 && randIn(0,1)<.46)
            {
                double offset=randIn(-23,23);
                bloom({x+offset,randIn(22,46),map.ground(x+offset)-3},randIn(13,34));
            }
            if(season>=2 ? x%208==0 : (x==96 || (x!=0 && x%352==0 && randIn(0,1)<.77 && x!=3168)))
                tree({x*1.,season>=2 ? 110. : 74.,a-29},randIn(150,233));
        }
    }
    // Shared border coordinates keep the cliff continuous between culling chunks.
    void cliff(const Course& map,int lo,int hi)
    {
        bool leftCut=false,rightCut=false;
        auto point=[&](double x,double depth,bool atEnd=false){
            double z=map.ground(x)-depth;
            if(atEnd ? rightCut : leftCut)return Vec{x,-48,z};
            double folds=6*std::sin(.041*x+.037*z)+3*std::cos(.135*x-.02*z)
                        +8*std::sin(.026*x+.4*std::sin(.093*z))+2*std::sin(.29*x+.2*z);
            double transition=std::clamp((depth-18.)/24.,0.,1.);
            return Vec{x,-42.-transition*(16.+folds),z};
        };
        int stride=map.workshop?4:8;
        for(int x=lo;x<hi;x+=stride)
        {
            if(map.tubeFloor(x) || map.openSpan(x+stride*.5) || map.carved(x+stride*.5)) continue;
            if(map.hill() && (map.workshop || x%16==0))
            {
                Vec p{x*1.,-48,map.ground(x)},q{x+(map.workshop?4.:16.),-48,map.ground(map.workshop?std::nextafter(x+4.,double(x)):x+16.)};
                if(std::abs(q.z-p.z)>32) m.quad(p,q,q-front*103,p-front*103,bark);
            }
            leftCut=map.workshop && map.carved(x-2);
            rightCut=map.workshop && map.carved(x+stride+2);
            for(double d=18;d<162;d+=8)
                m.quad(point(x,d+8),point(x+stride,d+8,true),point(x+stride,d,true),point(x,d),bark);
            double bottom=map.jungle?-970.:-620.;
            m.quad({double(x),-47,bottom},{x+double(stride),-47,bottom},point(x+stride,162,true),point(x,162),bark);
        }
    }

    void circuit(Vec p,double r,bool capped=false,bool bare=false)
    {
        // Recess both lower ends behind the main lane to keep its crossing readable.
        p=p+up*r;
        auto at=[&](double angle,double offset,double y){
            double fade=bare?0.:std::max(0.,1.-(1-std::cos(angle))*1.6);
            return p+spoke(angle)*(r+offset)+Vec{0,y+56*fade,0};
        };
        for(int i=0;i<120;++i)
        {
            double a=tau*i/120,b=tau*(i+1)/120;
            m.quad(at(a,0,-13),at(b,0,-13),at(b,0,25),at(a,0,25),i%4 ? carbon : steel);
            if(capped && std::cos((a+b)*.5)<-.68)
            {
                Vec v=at(a,0,-13),w=at(b,0,-13);
                m.quad(v,w,{w.x,w.y,p.z+r},{v.x,v.y,p.z+r},bark);
                continue;
            }
            m.quad(at(a,15,-13),at(a,15,25),at(b,15,25),at(b,15,-13),steel);
            m.quad(at(a,15,-13),at(b,15,-13),at(b,0,-13),at(a,0,-13),i%5 ? copper : ivory);
            for(double d:{-14.,25.})
            {
                m.beam(at(a,4,d),at(b,4,d),2,3,carbon);
                m.beam(at(a,4,d-1.1),at(b,4,d-1.1),.6,1.36,mint);
            }
            if(!bare && i%5==0)
            {
                Vec v=spoke(a);
                m.block(at(a,18,6),v*4,v.cross(front)*6,front*21,carbon);
                m.oval(at(a,17,-16),{1.8,1,1.8},ivory,6,4);
            }
        }
        if(bare)return;
        for(int sign:{-1,1})
        {
            Vec foot=p+right*(sign*(r+58))-up*r-front*18;
            Vec elbow=p+right*(sign*(r+14))-up*.26*r-front*18;
            m.beam(foot,elbow,15,14,carbon);
            m.beam(foot+front*7,elbow+front*7,3,4,copper);
            m.beam(foot-right*(sign*71),elbow,13,9,steel);
            m.box(foot,{47,47,19},copper);
        }
    }

    void track(const Course& map)
    {
        for(const auto& l:map.loops){
            bool bare=map.workshop&&!map.jungle;
            circuit({l.x,0,map.loopBase(l)},l.radius,map.hill()&&!bare,bare);
            for(int j=0;j<l.count;++j)for(bool exit:{false,true}){
                const auto& route=l.routes[j];
                double length=exit?route.runout:route.approach;
                if(length<.01)continue;
                auto a=l.lead(route,exit,0),b=l.lead(route,exit,length);
                Vec u{a.x,0,a.z},v{b.x,0,b.z};
                double angle=exit?route.finish:route.start;
                Vec base=spoke(angle)*8;
                if((exit?1:-1)*route.direction<0)std::swap(u,v);
                m.quad(u+front*13,v+front*13,v-front*25,u-front*25,carbon);
                m.quad(u+base+front*13,v+base+front*13,v+front*13,u+front*13,copper);
                m.beam(u+front*14,v+front*14,1,1,mint);
            }
        }
        for(auto s:map.shelves)
        {
            double w=s.right-s.left;
            Vec p{(s.left+s.right)/2,0,s.z};
            // The ivory deck owns the only surface at the landing height.
            // Recess the chassis on every side to avoid coplanar faces.
            m.box(p-up*7.75,{w-2,54,8.5},carbon);
            m.box(p-up*2,{w,57,4},ivory);
            m.box(p-up*6.5+front*27,{w-9,1,2},copper);
            for(int i:{-1,1})
            {
                Vec q=p+right*((w*.5-19)*i);
                m.tube(q-up*21,q-up*10,8,15,steel);
                m.tube(q-up*22,q-up*20,7,8,mint);
                m.box(q-up*7+front*27,{20,2,5},mint);
            }
        }
        for(size_t i=0;!map.hill() && i<map.pads.size();++i)
        {
            double x=map.pads[i];
            Vec p{x,0,map.ground(x)};
            m.tube(p-up*4,p+up*2,24,21,carbon,18);
            m.tube(p+up*2,p+up*8,15,15,steel,18);
            m.tube(p+up*8,p+up*11,20,20,mint,18);
            m.tube(p+up*11,p+up*13,18,18,black,18);
            for(int j=0;j<2;++j) for(int s:{-1,1})
                m.beam(p+up*(21+9*j)+right*(s*10),p+up*(28+9*j),3,3,mint);
        }
        for(double x:map.boosts)
        {
            Vec p{x,0,map.ground(x)};
            m.box(p,{94,58,8},carbon);
            for(int i=-2;i<=2;++i)
                for(int s:{-1,1})
                {
                    m.beam(p+Vec{i*17.,-30,4.+s*5},p+Vec{i*17.+7,-30,4},2,3,core);
                    m.block(p+Vec{i*17.,12.*s,4.4},{6,-12.*s,0},{2,1.*s,0},up*.4,copper);
                }
        }
        for(double at:{map.beacon,map.second,map.finish})
        {
            if((map.workshop && !map.jungle && (map.goalMode || at!=map.finish)) || !at || (map.jungle && at==map.finish)) continue;
            Vec p{at,34,map.ground(at)};
            bool end=at==map.finish;
            double h=end ? 180 : 90;
            m.tube(p,p+up*h,6,3,ivory,12);
            m.tube(p,p+up*14,12,10,copper);
            m.rim(p+up*h,20,4,carbon);
            m.rim(p+up*h+front*2,18,2,mint);
            m.beam(p+up*(h+9)-right*5,p+up*h+right*6,5,4,copper);
            m.beam(p+up*(h-9)-right*5,p+up*h+right*6,5,4,copper);
            if(end)
            {
                m.tube(p+up*h+front*15,p+up*h+front*72,3,3,copper);
                for(int i=0;i<6;++i) for(int j=0;j<3;++j)
                    m.box(p+Vec{5+i*10.,0,h-36-j*10.},{10,2,10},(i+j)%2 ? chalk : carbon);
            }
        }
    }

    // Closed ridgelines with broad shoulders, vertical gullies and finer strata.
    void island(Vec p,double radius,double height)
    {
        constexpr int edges=92,rows=45;
        double seed=randIn(0,tau),aspect=randIn(.63,1.04);
        Vec drift=radial(seed)*radius*randIn(.16,.48);
        auto surface=[&](double a,double t){
            double angle=a+.11*std::sin(4*t+seed)+.035*std::sin(11*t+3*a);
            double ridge=.21*std::sin(3*angle+seed)+.12*std::sin(7*angle+2*seed)
                        +.066*std::sin(14*angle+4*t)+.028*std::sin(27*a+11*t+seed);
            double ledge=.036*std::sin(33*t+3*a)+.014*std::sin(84*t+7*a);
            double r=radius*(1+ridge+ledge)*std::pow(std::max(.0,1-t*t),.55)*(1-.57*t);
            double z=height*(t+t*(1-t)*(.34*std::sin(4*a+seed)+.11*std::cos(15*a+9*t))
                     +.028*std::sin(16*a+seed+8*t)*std::sin(t*tau*.5));
            return p+Vec{r*std::cos(a),aspect*r*std::sin(a),z}+drift*(t*t);
        };
        for(int i=0;i<=rows;++i)
        {
            double t=std::sin(i*tau/(4*rows));
            for(int j=0;j<=edges;++j)
            {
                double a=(j%edges)*tau/edges;
                Vec pos=surface(a,t);
                Vec along=surface(a+.002,t)-surface(a-.002,t);
                Vec slope=surface(a,std::min(1.,t+.001))-surface(a,t-.001);
                Vec n=i==rows ? up : along.cross(slope).unit();
                int k=peaks.vertex(pos,n,jade);
                peaks.vertices[k].u=pos.x/640.+pos.y/1400.;
                peaks.vertices[k].v=-pos.z/640.+pos.y/900.;
                if(i && j)
                {
                    int q=k-edges-2;
                    peaks.tri(q,q+1,k);
                    if(i!=rows) peaks.tri(q,k,k-1);
                }
            }
        }
    }
    void vista(const Course& map)
    {
        for(int x=-5600;x<map.finish+5700;x+=925)
        {
            island({double(x),randIn(3950,6400),-590},randIn(810,1480),randIn(885,1870));
        }
        for(auto f:map.falls)
        {
            if(map.hill()) continue; // the bridge banks frame these falls
            Vec high{f.x,545,f.top};
            double depth=f.top+490;
            constexpr int edges=25;
            std::array<Vec,edges> last{};
            for(int row=0;row<=16;++row)
            {
                double t=row/16.;
                std::array<Vec,edges> ring;
                for(int j=0;j<edges;++j)
                {
                    double angle=tau*j/edges;
                    double radius=.84+.36*t+.095*std::sin(7*angle+t*3)+randIn(-.055,.055);
                    ring[j]=high+radial(angle)*(radius*f.width)-up*(depth*t+randIn(-6,6));
                }
                for(int j=0;j<edges;++j)
                {
                    int k=(j+1)%edges;
                    if(!row) m.quad(ring[j],ring[k],high,high,jade);
                    else
                    {
                        Paint face=row<3 ? jade : Paint{0x526265,.84};
                        m.quad(ring[j],ring[k],last[k],last[j],face.tint(randIn(.78,1.14)));
                        if(row<10 && std::abs(std::cos(tau*j/edges))>.61 && randIn(0,1)<.27)
                            ledges.push_back(ring[j]);
                    }
                }
                last=ring;
            }
            for(int j:{-1,1})
            {
                Vec p=high+right*(f.width*.7*j)+front*f.width*.52;
                tree(p,randIn(102,167));
                ledges.push_back(p);
            }
        }
    }

    std::vector<Vec> ledges;
    void water(const Course& map)
    {
        constexpr int cols=138;
        int rows=int((map.finish+12800)/54);
        int start=int(m.vertices.size());
        for(int i=0;i<=rows;++i)
            for(int j=0;j<cols;++j)
            {
                double x=-6400+54*i,y=-620+51*j;
                double z=-441+3*std::sin(.015*x+.03*y)+1.4*std::cos(.028*x-.063*y);
                // Recess the near water beneath the deep valley. Preserve the
                // offshore horizon and waterfall pools behind the track.
                if(map.hill()) z-=124*std::clamp((400-y)/240.,0.,1.);
                if(map.forest()) z=-820.+380*std::clamp((y-450)/1400.,0.,1.);
                Vec n{-.045*std::cos(.015*x+.03*y)+.0392*std::sin(.028*x-.063*y),
                      -.09*std::cos(.015*x+.03*y)-.0882*std::sin(.028*x-.063*y),1};
                double shallows=.94+.21*std::sin(.003*x+.007*y)+.11*std::cos(.008*x-.013*y);
                int waterIndex=m.vertex({x,y,z},n.unit(),lagoon.tint(shallows));
                double distance=2;
                for(auto f:map.falls)
                {
                    double dx=std::max(0.,std::abs(x-f.x)-.44*f.width);
                    double dy=y-(f.lip(map.hill())-64);
                    distance=std::min(distance,std::hypot(dx,dy)/128.);
                }
                m.vertices[waterIndex].v=distance;
                if(i && j)
                {
                    int k=start+i*cols+j;
                    m.tri(k-cols-1,k-1,k);
                    m.tri(k-cols-1,k,k-cols);
                }
            }
        waterfalls(map);
    }
    void waterfalls(const Course& map)
    {
        for(auto f:map.falls)
        {
            // The lip rolls over the rock, then height follows free-fall time squared.
            // Each column shares vertices with its neighbours, avoiding overlapping strips.
            double base=map.hill()?-590.:-474.;
            if(map.workshop) base=std::min(base,f.top-264.);
            for(auto zone:map.pools)
                if(f.x>=zone.left && f.x<=zone.right && f.top>=zone.surface)
                    base=std::max(base,zone.surface-6);
            constexpr int bands=56,steps=38;
            for(int k=0;k<=steps;++k)
                for(int j=0;j<=bands;++j)
                {
                    double u=double(j)/bands,t=double(k)/steps;
                    double x=f.x+(u-.5)*f.width*(map.hill()?1.22+.04*t*t:1.+.21*t*t);
                    double flutes=1.3*std::sin(u*59+4*t)+.6*std::sin(u*123+3*t);
                    double curl=map.hill()?21.:72.;
                    double y=f.lip(map.hill())+curl*std::exp(-21*t)-64*t+flutes;
                    double drop=f.top-base;
                    double z=f.top+8-drop*t*t;
                    Vec normal=Vec{ .24*std::cos(u*59+4*t),-1,(21*curl*std::exp(-21*t)+64)/(1+2*t*drop)}.unit();
                    int v=m.vertex({x,y,z},normal,Paint{0x529cb1,.24});
                    m.vertices[v].u=u;
                    m.vertices[v].v=t;
                    if(j && k)
                    {
                        int q=v-bands-2;
                        m.tri(q,v-1,q+1);m.tri(v-1,v,q+1);
                    }
                }
        }
    }
};

inline Mesh rotor()
{
    Mesh m;
    for(int i=0;i<3;++i)
    {
        Vec d=spoke(i*tau/3),e=d.cross(front);
        m.quad(d*10-e*15,d*218-e*5,d*225+e*5,d*34+e*17,ivory);
        m.beam(d*218,d*234,6,11,copper);
    }
    m.oval({},{24,22,24},carbon,16,8);
    m.rim(front*17,13,3,mint);
    return m;
}

// Leaves pivot around their stems in the foreground.
inline Mesh grass()
{
    Garden g(573);
    for(int j=0;j<37;++j)
    {
        Vec a{g.randIn(-23,23),0,0};
        Vec b=a+Vec{g.randIn(-9,9),2,g.randIn(9,19)};
        Vec mid=(a+b)*.5+up*2;
        Paint blade=Paint{0x80c62f,.8}.tint(g.randIn(.64,1.27));
        g.m.quad(a-right*.57,a+right*.57,mid+right*.37,mid-right*.37,blade.tint(.75));
        g.m.quad(mid-right*.37,mid+right*.37,b+right*.04,b-right*.04,blade);
    }
    return std::move(g.m);
}
}
