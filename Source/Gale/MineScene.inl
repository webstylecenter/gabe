// Positive modelling depth recedes from the player. Keep all mine detail
// outside the collision lane, even when looking down from a high route.
{
    constexpr Paint timber{0x825132,.88}, iron{0x35414a,.41,.62}, wick{0xffbc53,.3,0,5};
    auto illuminate=[&](Vec p){
        auto* lamp=NewObject<UPointLightComponent>(Stage.Get());
        lamp->SetupAttachment(Stage->GetRootComponent());
        lamp->SetMobility(EComponentMobility::Movable);
        lamp->SetRelativeLocation(HillPos(p.x,p.z,-p.y));
        lamp->SetLightColor(FLinearColor(1,.49f,.16f));
        lamp->bUseInverseSquaredFalloff=false;
        lamp->SetIntensity(13.f);
        lamp->SetAttenuationRadius(960);
        lamp->SetVolumetricScatteringIntensity(0);
        lamp->SetCastShadows(false);
        lamp->MaxDrawDistance=6500;
        lamp->RegisterComponent();
    };
    if(c.mine()){
        Mesh outcrops;
        Static.box({c.finish*.5,1160,280},{c.finish+6000,30,6400},Paint{0x112532,.95,0,.09});
        // One continuous rear wall, with the galleries recessed into it.
        auto rear=[](int i,int j){
            double x=i*68.,z=j*80.;
            double depth=798+64*std::sin(i*.69+j*.17)+38*std::sin(i*4.7-j*.95)
                          +27*std::sin(i*1.25+j*1.91);
            return Vec{x+13*std::cos(j*1.7+i*.23),depth,z+16*std::sin(i*1.8+j*.9)};
        };
        for(int i=-24;i<c.finish/68+24;i++)
            for(int j=-24;j<34;j++)
                outcrops.quad(rear(i,j),rear(i+1,j),rear(i+1,j+1),rear(i,j+1),bark);
        // Broken galleries on two planes, with occasional lights at depth.
        FRandomStream random(701);
        for(int layer=0;layer<2;layer++){
            for(double x=-900;x<c.finish+900;x+=random.FRandRange(490,820)){
                double depth=layer?228:560;
                bool opening=false;
                for(const auto& d:c.decorations)
                    if(d.kind==4 && std::abs(d.x-(x+255))<390+d.width*.55)opening=true;
                if(opening && layer)continue;
                for(int i=0;i<4;i++)
                    Static.beam({x+i*106.,depth,-1450},{x+i*106.,depth,2400},10,10,timber);
                for(double z=-880+random.FRandRange(0,320);z<1900;z+=random.FRandRange(418,640)){
                    Vec a{x,depth,z};
                    for(int i=0;i<4;i++){
                        Vec foot=a+right*(i*106.);
                        Static.beam(foot+up*48,foot+up*89+right*106,5,6,timber);
                        Static.beam(foot-up*65,foot+right*62,7,8,timber);
                        Static.beam(foot,foot+right*106,24,11,timber);
                        Static.beam(foot+up*48,foot+up*48+right*106,4,4,iron);
                        Static.box(foot+up*7,{12,12,8},iron);
                        if(i==1 || i==3){
                            Static.tube(foot+right*36,foot+right*36-up*18,1,1,iron,5);
                            Static.oval(foot+right*36-up*23,{4,4,7},wick,6,4);
                        }
                    }
                    if(opening)continue;
                    Vec shelf=a+right*450+up*254;
                    outcrops.oval(shelf,{134,68,67},bark,11,6);
                    outcrops.oval(shelf+Vec{52,72,61},{128,172,140},bark,9,6);
                    outcrops.tube(shelf+up*30,{shelf.x+48,930,shelf.z+154},91,196,bark,10,true);
                    for(int i=0;i<11;i++){
                        Vec root=a+right*(365+i*17.)+up*230;
                        double len=random.FRandRange(52,164);
                        outcrops.tube(root,root-up*len+right*(12*std::sin(i)),random.FRandRange(13,25),1,bark,6,true);
                    }
                }
            }
        }
        // The formations project from continuous rock. Build the sunlit
        // ledge as a spur of this wall, widening all the way to the cavern floor.
        for(const auto& d:c.decorations)if(d.kind==4){
            // Indirect light reflected off the planted shelf reveals its base.
            auto* bounce=NewObject<UPointLightComponent>(Stage.Get());
            bounce->SetupAttachment(Stage->GetRootComponent());
            bounce->SetMobility(EComponentMobility::Movable);
            bounce->SetRelativeLocation(HillPos(d.x-80,d.z+25,-c.galleryDepth+169));
            bounce->SetLightColor(FLinearColor(.71f,.88f,1.f));
            bounce->bUseInverseSquaredFalloff=false;
            bounce->SetIntensity(3.8f);
            bounce->SetAttenuationRadius(1040);
            bounce->SetVolumetricScatteringIntensity(0);
            bounce->SetCastShadows(false);
            bounce->RegisterComponent();
            auto ledge=[&](int i,int j){
                double t=i/10.,drop=j*39.,u=std::min(1.,drop/215.);
                double width=d.width*(1.17+.28*u);
                double x=d.x+t*width+6*std::sin(i*4.3+j*.45);
                double y=c.galleryDepth-83-24*u+std::pow(std::abs(t),5)*590
                         +15*std::sin(i*2.35+j*.36)+7*std::sin(i*16.4+j*7.9);
                double z=d.z-7-drop+5*std::sin(i*13.7+j*.8);
                return Vec{x,y,z};
            };
            for(int i=-10;i<10;i++){
                Vec a=ledge(i,0),b=ledge(i+1,0);
                outcrops.quad(a,b,{b.x,920,b.z},{a.x,920,a.z},bark);
                for(int j=0;j<68;j++)
                    outcrops.quad(ledge(i,j+1),ledge(i+1,j+1),ledge(i+1,j),ledge(i,j),bark);
            }
        }
        Model(outcrops,false,mineRock);
    }
    for(const auto& d:c.decorations){
        Vec anchor{d.x,53,d.z};
        if(d.kind==3){
            double side=d.model==2?26.:d.model==3?-26.:0.;
            Vec p=anchor+right*side+up*(d.model==0?18.:d.model==1?-40.:-20.);
            if(side){
                Static.box(anchor,{6,8,24},timber);
                Static.beam(anchor,anchor+right*side,5,4,iron);
                Static.beam(anchor-up*10,anchor+right*(side*.65),3,3,bronze);
            }
            if(d.model)Static.tube(anchor+right*side,p+up*13,1.3,1.3,iron,7);
            else {
                Static.box(anchor+up*3,{25,22,6},timber);
                if(c.mine()){
                    Vec post=anchor+right*35+Vec{0,32,0};
                    Static.beam(post-up*22,post+up*172,16,16,timber);
                    Static.beam(post+up*146-right*96,post+up*146+right*96,18,14,timber);
                    for(double sign:{-1.,1.}){
                        Static.beam(post+up*96,post+up*146+right*(sign*58),10,10,timber);
                        Static.box(post+up*(87+sign*44),{18,18,7},iron);
                    }
                }
            }
            Static.tube(p-up*10,p+up*10,7,7,wick,10);
            for(double s:{-1.,1.}){
                Static.tube(p+up*(s*10),p+up*(s*13),11,9,bronze);
                Static.tube(p+right*(s*7)+front*5-up*10,p+right*(s*7)+front*5+up*10,1,1,iron,6);
            }
            Static.tube(p+up*13,p+up*17,9,3,iron);
            illuminate(p+front*39);
        }
        if(d.kind==4){
            // A shadowed cone scatters in the background fog. Keep its
            // widest section clear of the playable plane.
            double spread=std::min(d.width*.6,195.);
            double height=std::max(d.height,spread*1.6);
            double offset=spread*.62;
            auto* sunbeam=NewObject<USpotLightComponent>(Stage.Get());
            sunbeam->SetupAttachment(Stage->GetRootComponent());
            sunbeam->SetMobility(EComponentMobility::Movable);
            sunbeam->SetRelativeLocation(HillPos(d.x+offset,d.z+height,-c.galleryDepth+45));
            sunbeam->SetRelativeRotation(FVector(-offset,-45,-height).Rotation());
            sunbeam->SetInnerConeAngle(2.f);
            sunbeam->SetOuterConeAngle(float(FMath::RadiansToDegrees(std::atan(spread/height))));
            sunbeam->bUseInverseSquaredFalloff=false;
            sunbeam->SetLightColor(FLinearColor(.86f,.97f,1.f));
            sunbeam->LightFalloffExponent=2.f;
            sunbeam->SetIntensity(54.f);
            sunbeam->SetAttenuationRadius(float(height*6.2));
            sunbeam->SetVolumetricScatteringIntensity(4.4f);
            sunbeam->SetCastShadows(true);
            sunbeam->SetCastVolumetricShadow(true);
            sunbeam->MaxDrawDistance=7000;
            sunbeam->RegisterComponent();
        }
    }
}
