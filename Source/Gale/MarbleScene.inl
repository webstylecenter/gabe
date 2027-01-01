if(c.marble() || !c.forge.empty()){
    if(auto* mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_Marble.M_Marble")))
        Magma=UMaterialInstanceDynamic::Create(mat,this);
}
if(c.marble()){
    // Background rock faces become recessed, coursed stone in the vaults.
    for(const auto& d:c.decorations)if(d.kind==0 && d.layer<0){
        double left=d.x-d.width*.5,end=left+d.width;
        Static.box({d.x,106,d.z+d.height*.5},{d.width,14,d.height},Paint{0x1e112c});
        for(int row=0;row*20<d.height;++row){
            double h=std::min(20.,d.height-20*row);
            for(double u=left-20*(row%2);u<end;u+=40){
                double l=std::max(u,left),r=std::min(end,u+40);
                if(r-l<1 || h<1)continue;
                Static.box({(l+r)*.5,96,d.z+row*20+h*.5},{r-l-1,8,h-1},
                    Paint{0x50335e,.84,0,.045}.tint(.85+.13*std::sin(u*6+row)));
            }
        }
        for(double u=left+96;u<end-24;u+=224){
            Static.tube({u,78,d.z},{u,78,d.z+d.height},16,14,Paint{0x31564f},16,true);
            for(double z=d.z+46;z<d.z+d.height-18;z+=160){
                Static.tube({u,78,z-4},{u,78,z+4},18,18,bronze);
                Static.oval({u,59,z},{4,3,7},Paint{0xff6419,.5,0,2.4});
            }
        }
    }
    // Broken limestone porticoes, on a separate plane behind the route.
    constexpr Paint stone{0xb3bda1},lightStone{0xe4ddbb};
    for(double x=90;x<c.finish+450;x+=790){
        double floor=c.blocks?-240.:c.ground(x)-240;
        if(c.blocks)for(auto& part:c.decks)if(part.block() && part.left<=x && part.right>=x)
            floor=std::max(floor,part.height(x,0,0)-240.);
        double y=360+95*std::sin(x*.01);
        for(int j=0;j<5;j++){
            double u=x+j*64,top=floor+(j==4?268.:384.);
            Static.tube({u,y,floor},{u,y,top},18,14,stone,16,true);
            for(int i=0;i<12;i++){
                double a=i*Gale::tau/12;
                Static.tube({u+17*std::cos(a),y+17*std::sin(a),floor},{u+14*std::cos(a),y+14*std::sin(a),top},2,1.5,lightStone,6);
            }
            Static.box({u,y,top},{44,46,9},lightStone);
            Static.tube({u,y,top-16},{u,y,top-4},15,22,stone);
        }
        Static.box({x+96,y,floor+400},{252,52,24},stone);
        Static.box({x+96,y,floor+414},{265,57,6},lightStone);
        for(double u=x-12;u<x+215;u+=18)
            Static.box({u,y-27,floor+400},{10,4,14},bronze);
        for(double side:{-1.,1.})Static.beam({x+96,y,floor+456},{x+96+side*134,y,floor+416},56,11,lightStone);
    }
}
for(auto& f:c.forge){
    using K=Gale::ForgeKind;
    Mesh mesh;
    bool lava=f.kind==K::Lava || f.kind==K::Surge;
    if(lava){
        mesh.mapped=true;
        mesh.box({f.w*.5,0,-f.h*.5},{f.w,88,f.h},Paint{0xff4012,.4,0,1});
        // Rounded lobes at the advancing edge break up the vertical wall.
        if(f.kind==K::Surge)for(double z=10;z<f.h;z+=19)
            mesh.oval({f.w-3,0,-z},{9+4*std::sin(z),46,16},Paint{0xff4012,.4,0,1});
        else for(double u=6;u<f.w-5;u+=13)
            mesh.oval({u,-41,-1},{9,5,2.4+1.5*std::sin(u)},Paint{0xff4012,.4,0,1},8,4);
        for(auto& v:mesh.vertices){
            v.u=v.p.x+v.p.y*.22;
            v.v=v.p.z-(v.n.z>.5?(v.p.y+44)*.42:0);
        }
    }else if(f.kind==K::Jet){
        constexpr Paint flame{0xff4105,.3,0,3.8};
        double r=f.w*.5;
        mesh.oval({r,0,0},{r,r,12},flame);
        mesh.oval({r,-r*.55,1},{r*.72,r*.69,8},core);
        for(int i=0;i<4;i++)mesh.oval({r+std::sin(i*4.)*r*.5,0,-14.-6*i},{3,3,4},flame);
    }else if(f.kind==K::Plate){
        mesh.box({f.w*.5,0,0},{f.w,64,4},steel);
        mesh.box({f.w*.5,0,4},{f.w*.84,66,5},mint);
    }else if(f.kind==K::Disc){
        for(double z=0;z<f.h+32;z+=12){
            mesh.tube({0,0,-z},{0,0,-z-12},3,3,steel);
            mesh.tube({0,0,-z},{0,0,-z-5},5,5,alloy);
        }
        Static.box({f.x+f.w*.5,0,f.y+f.h+32},{38,47,10},bronze);
    }
    ForgeParts.Add(mesh.indices.empty()?nullptr:Model(mesh,false,lava?Magma.Get():nullptr));
}
