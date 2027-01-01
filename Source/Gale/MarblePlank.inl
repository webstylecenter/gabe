double span=d.right-d.left,depth=d.depth();
if(d.type==Gale::Press){
    plank.box({0,0,-11},{span,68,21},steel);
    for(double z:{-19.,-3.})plank.box({0,0,z},{span,72,5},alloy);
    int teeth=std::max(1,int(span/18));
    for(int i=0;i<teeth;i++){
        double u=span*((i+.5)/teeth-.5);
        plank.tube({u,-35,-11},{u,-39,-11},3,2,gold);
        for(double y:{-21.,14.})plank.tube({u,y,-21},{u,y,-50},std::min(8.,span*.45),.15,ivory);
    }
}else if(d.type==Gale::Weight){
    plank.box({0,0,-span*.5},{span,50,span},Paint{0x176449});
    for(double side:{-1.,1.}){
        plank.box({side*span*.42,-26,-span*.5},{span*.11,5,span*.94},Paint{0xaafa72});
        plank.box({0,-26,-span*.5+side*span*.42},{span*.89,5,span*.11},Paint{0xaafa72});
    }
    plank.tube({0,-26,-span*.5},{0,-31,-span*.5},span*.31,span*.19,mint,4);
}else if(d.type==Gale::Portcullis){
    plank.tube({0,0,-depth},{0,0,0},span*.48,span*.48,Paint{0x438975,.29,.62},20,true);
    for(double z:{-depth+5.,-6.})plank.box({0,0,z},{span,64,10},bronze);
    plank.box({0,0,-depth+2},{span,66,3},gold);
}else{
    for(double z=0;z<depth;z+=20){
        double size=std::min(20.,depth-z);
        plank.box({0,0,-z-size*.5},{span,70,size-.3},Paint{0x78538a});
        for(int i=0;i<3;i++)plank.box({span*(i-1)/3,-36,-z-size*.5},{span/3-1,4,size-.8},Paint{0xae87c3});
    }
    plank.box({0,0,-5},{span,78,10},leaf);
    plank.box({0,0,-12},{span,76,4},gold);
}
