// Separate stands give the renderer short bounds to cull along the route.
for(int Start=-960;Start<Course.finish+960;Start+=960)
{
    using namespace Gale::Art;
    Garden Forest(unsigned(Start+1739));
    auto Random=[&](double A,double B){return Forest.randIn(A,B);};
    auto& Wood=Forest.m;
    for(int Layer=0;Layer<3;++Layer)
    for(double X=Start+Random(0,84);X<Start+960;X+=Random(105,225))
    {
        if(Course.insidePassage(X) || (Course.jungle && (std::abs(X-6496)<200 || std::abs(X-Course.bridgeX)<410 ||
           std::abs(X-(Course.second-256))<280))) continue;
        bool Burnt=Course.scorched(X);
        double H=Random(550,1050)+Layer*180;
        double Width=Random(13,38)+Layer*8;
        Vec Base{X,Random(226,370)+Layer*480,(Course.blocks?Course.spawn.z:Course.ground(X))-Random(140,310)};
        Paint Timber=Paint{Burnt?0x2b2020u:0x493d28u}.tint(Random(.55,1.18));
        Vec Axis{Random(-156,156),Random(-65,65),H};
        Vec Last=Base;
        for(int I=1;I<=7;++I)
        {
            double T=I/7.;
            Vec P=Base+Axis*T+right*(18*std::sin(T*8+X));
            Wood.tube(Last,P,Width*(1.22-T),Width*(1.1-T),Timber,10);
            Last=P;
            if(I<3) continue;
            Vec Reach=radial(Random(0,6.28))*Random(92,214)+up*Random(30,170);
            Vec Fork=P+Reach*.55+up*30;
            Wood.tube(P,Fork,Width*.45,Width*.26,Timber,7);
            Wood.tube(Fork,P+Reach,Width*.27,2,Timber,7);
            if(!Burnt)
            {
                Vec Tip=P+Reach;
                if(Layer>0) Wood.oval(Tip,{162,100,66},Paint{0x184c36}.tint(Random(.5,1.32)),9,6);
                Vec Tail=Fork;
                for(int N=1;N<=10;++N)
                {
                    Vec Drop=Fork-up*(N*21.)+right*(8*std::sin(N*.57));
                    Wood.tube(Tail,Drop,2.1,1.8,Paint{0x34572a},5);
                    Tail=Drop;
                    if(N%2) Wood.tube(Tail,Tail+right*12-up*16,6,.1,leaf,5);
                }
            }
        }
        if(!Layer && !Burnt) Forest.palm(Base+up*110,Random(320,530));
        if(!Layer && Burnt)
        {
            Vec Root{X,92,(Course.blocks?Course.spawn.z:Course.ground(X))-4};
            Wood.tube(Root,Root+up*112+right*20,24,12,Timber,9);
            if(Root.z<-440) continue;
            for(int J=0;J<6;++J)
            {
                Vec Coal=Root+right*Random(-34,34)+up*Random(6,23);
                double Height=Random(16,54),Radius=Random(3,10);
                Vec Bend=Coal+up*(Height*.46)+right*(Radius*.5);
                Wood.tube(Coal,Bend,Radius,Radius*.62,Paint{0xff520c,.5,0,2},7);
                Wood.tube(Bend,Bend+up*(Height*.54)-right*7,Radius*.62,.3,Paint{0xb62006,.5,0,1.3},7);
                Wood.oval(Coal+front*Radius+up*4,{Radius*.65,2,Height*.28},Paint{0xffaa18,.5,0,3},8,5);
            }
        }
    }
    if(!Wood.indices.empty()) Model(Wood);
    AddPalms(Forest);
}

// Leave the camera side of each bore open. The same samples drive riding,
// collision at both lips and the rings in the final straight.
if(Course.jungle)
{
    using namespace Gale::Art;
    auto* RockFace=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_cliff_side.M_cliff_side"));
    for(auto& Path:Course.passages)
    {
        Mesh ShellWall,Inside;
        auto A=Path.line.front(),B=Path.line.back();
        if(Path.spiral)
        {
            for(int I=-10;I<=10;++I)
            {
                double Y=126-std::pow(I*.1,2)*34;
                Vec P{A.x+I*15.,Y,A.z-72};
                Inside.tube(P,P+up*536,12,10,Paint{I%2?0x60271au:0x81351au},10);
            }
            // The tread and the runner trace the same helix in all three axes.
            auto Rail=[&](size_t I,double Width)
            {
                double U=Path.distance[I]*Gale::tau/512.;
                return Vec{Path.line[I].x+Width*std::sin(U),37-(37+Width)*std::cos(U),Path.line[I].z};
            };
            for(size_t I=1;I<Path.line.size();++I)
            {
                Vec P=Rail(I-1,-14),Q=Rail(I-1,14),S=Rail(I,-14),T=Rail(I,14);
                Inside.quad(P,Q,T,S,Paint{I%6?0xa35b24u:0xbc762du});
                Inside.quad(Q-up*9,T-up*9,T,Q,bark);
                Inside.quad(S-up*9,P-up*9,P,S,bark);
                Inside.quad(P-up*9,S-up*9,T-up*9,Q-up*9,bark);
                for(double W:{-14.,14.})
                    Inside.tube(Rail(I-1,W)-up*2,Rail(I,W)-up*2,2,2,bronze,8);
            }
            Model(Inside);
            continue;
        }
        for(double X=A.x;X<B.x;X+=32)
        {
            double Y=83+5*std::sin(X*.037);
            ShellWall.box({X+16,Y+54,B.z+70},{32,108,1440},bark);
        }
        auto edge=[&](size_t k,double offset,double depth)
        {
            auto L=Path.line[k?k-1:0],Rim=Path.line[std::min(k+1,Path.line.size()-1)];
            double Len=std::hypot(Rim.x-L.x,Rim.z-L.z);
            return Vec{Path.line[k].x-offset*(Rim.z-L.z)/Len,depth,Path.line[k].z+offset*(Rim.x-L.x)/Len};
        };
        for(size_t K=1;K<Path.line.size();++K)
        {
            auto band=[&](double L,double H,double Y,Paint C){
                Inside.quad(edge(K-1,L,Y),edge(K,L,Y),edge(K,H,Y),edge(K-1,H,Y),C);
            };
            band(-4,58,50,Paint{0x2b0d13});
            band(0,7,48,Paint{0x7d301d});
            band(-19,0,-38,Paint{K%4?0x874329u:0xa46030u});
            band(55,74,-38,Paint{K%4?0x643122u:0x7e4521u});
            band(-4,0,-39,bronze);
            band(55,59,-39,bronze);
            Inside.quad(edge(K-1,0,-38),edge(K,0,-38),edge(K,0,50),edge(K-1,0,50),bark);
            Inside.quad(edge(K-1,55,50),edge(K,55,50),edge(K,55,-38),edge(K-1,55,-38),bark);
            if(K%12==1)
            {
                Inside.beam(edge(K,0,46),edge(K,55,46),6,6,carbon);
                Inside.oval(edge(K,39,41),{3,4,5},Paint{0xff6317,.4,0,6},8,5);
            }
        }
        Model(ShellWall,false,RockFace);
        Model(Inside);
    }
    // The first fight takes place inside the scorched rock arch.
    Mesh Cavern,Char;
    double Mid=Course.second-256;
    for(int I=-12;I<=12;++I)
    {
        double X=Mid+I*22.;
        double Ceiling=250-44*std::cos(.7*I);
        Cavern.box({X,156,120},{23,84,540},bark);
        Cavern.oval({X,30,Ceiling+70},{44,102,77},bark,12,8);
        Char.tube({X,81,-4},{X+12,81,Ceiling+10},19,16,Paint{I%3?0x421f1au:0x583025u},10);
        if(I%3==0)
            Char.oval({X,56,Ceiling-67},{4,5,8},Paint{0xff5810,.35,0,5},9,6);
    }
    Model(Cavern,false,RockFace);
    Model(Char);
}
