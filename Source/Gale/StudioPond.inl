// The play plane stays open. A shallow shelf, water surface and curved bank
// recede behind it. The front pane uses the same waterline as collision.
const double span=zone.right-zone.left,level=zone.surface;
const int sections=int(std::ceil(span/12.));
Mesh pond,bank,bedrockShelf;
auto shore=[&](double u){
    return 72.+std::min(238.,span*.45)*std::sin(u*Gale::tau*.5)+12.*std::sin(u*19.);
};
auto sprayAt=[&](double x){
    double distance=2;
    for(auto fall:c.falls)
        if(fall.top>level)distance=std::min(distance,std::max(0.,std::abs(x-fall.x)-fall.width*.38)/48.);
    return distance;
};
for(int i=0;i<=sections;++i)
{
    double u=double(i)/sections,x=zone.left+u*span,farY=shore(u);
    double spray=sprayAt(x);
    for(int j=0;j<=12;++j)
    {
        double t=j/12.,y=32+(farY-32)*t;
        double z=level+.7*std::sin(x*.07+y*.12);
        int k=pond.vertex({x,y,z},Vec{.04*std::cos(x*.08),.09*std::sin(y*.17),1}.unit(),lagoon);
        pond.vertices[k].v=std::min(2.,spray+std::abs(y-107.)/76.);
        if(i && j){pond.tri(k-14,k-1,k);pond.tri(k-14,k,k-13);}
    }
    if(i==0)continue;
    double prev=zone.left+span*(i-1)/sections;
    Vec a{prev,shore(double(i-1)/sections),level},b{x,farY,level};
    Vec lowA{prev,42,zone.bottom},lowB{x,42,zone.bottom};
    // Give the pool a solid floor even where a waterfall crosses its rear bank.
    Vec rimA{prev,68,level-2},rimB{x,68,level-2};
    bedrockShelf.quad(lowA,lowB,rimB,rimA,Paint{0x275457});
    bank.quad(rimA,rimB,b,a,Paint{0x275457});
    double bed=c.ground(x);
    if(bed<level-24 && bed>=zone.bottom)
    {
        double size=3+2*std::sin(x*.39);
        Static.oval({x,31,bed+1},{6+size,7,size},Paint{0x486766},8,5);
        if(i%5==1)for(int n=-2;n<=2;++n){
            Vec root{x,40,bed};
            Static.tube(root,root+right*(n*5.)+up*(21+9*std::sin(x+n)),2.6,.1,Paint{0x37804c},5);
        }
    }
    if(spray<.2)continue;
    double h=27.+12*std::cos(x*.04)+6*std::sin(x*.31);
    bank.oval(b-up*6,{17,28,h+9},Paint{0x435951}.tint(.85+.25*std::sin(x*.11)),9,6);
    if(i%3==0)
    {
        Vec root=b-front*4+up*h*.6;
        for(int n=-3;n<=3;++n){
            Vec tip=root+right*(n*6.)+front*(6*std::sin(n*8.))+up*(31.-std::abs(n)*6+7*std::sin(x+n));
            Static.tube(root,tip,2.4,.15,n%2?leaf:jade,5);
        }
    }
    if(i%6==1 && farY>105)
    {
        Vec pad{x,farY*.43,level+2};
        Static.oval(pad,{14,12,1.3},Paint{0x568139},12,5);
        Static.oval(pad+right*17+front*9,{8,7,.95},jade,10,5);
        if(i%12==1){
            for(int n=0;n<6;++n)
                Static.oval(pad+radial(n*Gale::tau/6)*3+up*3,{2.6,2.6,2.3},Paint{0xffbcd5},7,4);
            Static.oval(pad+up*4,{2,2,2},gold,7,4);
        }
    }
}
for(double edgeX:{zone.left,zone.right})
{
    Vec basePoint{edgeX,48,level};
    for(int k=-2;k<=2;++k){
        Vec stone=basePoint+right*(6.*k)+front*(k*13.);
        bank.oval(stone,{16,22,10+6*std::cos(k*2.)},jade,9,6);
        for(int n=-2;n<=2;++n)
            Static.tube(stone,stone+up*(22+12*std::sin(k+n*3.))+right*(n*5.),2,.1,leaf,5);
    }
}
Model(bedrockShelf,false,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_cliff_side.M_cliff_side")));
Model(pond,true)->SetCastShadow(false);
if(!bank.indices.empty())Model(bank,false,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_IslandMoss.M_IslandMoss")));

