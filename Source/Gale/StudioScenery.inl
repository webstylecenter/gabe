// Instances share the two static meshes. Each rig has its own animation phase.
UInstancedStaticMeshComponent* PalmBatches[3]={};
USkeletalMesh* PalmRig=nullptr;
UAnimSequence* PalmClip=nullptr;
auto PlacePalm=[&](const Gale::Course::Decoration& tree,double depth){
    const int id=tree.model;
    if(id<1 || id>3)return false;
    FVector origin=HillPos(tree.x,tree.z-tree.bury,-depth);
    auto transform=[&](const FBox& bounds){
        FVector size=bounds.GetSize();
        double width=4.*tree.width/FMath::Max(size.X,1.);
        // Keep the canopy behind the player and the trunk inside the turf.
        double thickness=FMath::Min(width,8.*(FMath::Abs(depth)-6.)/FMath::Max(size.Y,1.));
        FVector scale(width,thickness,4.*(tree.height+tree.bury)/FMath::Max(size.Z,1.));
        return FTransform(FQuat::Identity,origin-FVector(0,0,bounds.Min.Z*scale.Z),scale);
    };
    auto prepare=[&](UPrimitiveComponent* component){
        component->SetupAttachment(Stage->GetRootComponent());
        component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        component->SetGenerateOverlapEvents(false);
        component->SetCanEverAffectNavigation(false);
    };
    if(id==3){
        if(!PalmRig)PalmRig=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Palms/Palm3.Palm3"));
        if(!PalmClip)PalmClip=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Palms/Palm3_Anim.Palm3_Anim"));
        if(!PalmRig || !PalmClip)return false;
        auto* palm=NewObject<USkeletalMeshComponent>(Stage.Get());
        prepare(palm);
        palm->SetSkeletalMesh(PalmRig);
        palm->SetRelativeTransform(transform(PalmRig->GetBounds().GetBox()));
        palm->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
        palm->RegisterComponent();
        palm->PlayAnimation(PalmClip,true);
        palm->SetPosition(FMath::Frac(FMath::Abs(tree.x)*.0231)*PalmClip->GetPlayLength(),false);
        return true;
    }
    auto*& batch=PalmBatches[id];
    if(!batch){
        auto* asset=LoadObject<UStaticMesh>(nullptr,id==1?TEXT("/Game/Palms/Palm1.Palm1"):TEXT("/Game/Palms/Palm2.Palm2"));
        if(!asset)return false;
        batch=NewObject<UInstancedStaticMeshComponent>(Stage.Get());
        prepare(batch);
        batch->SetStaticMesh(asset);
    }
    batch->AddInstance(transform(batch->GetStaticMesh()->GetBoundingBox()));
    return true;
};
// Camera looks toward positive art Y. Scenery is outside the collision plane.
for(auto d:c.decorations)
{
    if(d.kind==2)
    {
        // Block platforms span art Y = 4..38, regular banks span -38..38.
        double depth=d.layer>0 && !d.oneWay ? -24. : 22.;
        Vec base{d.x,depth,d.z};
        if(d.mounted)palmPerch(Static,d,base);
        if(PlacePalm(d,depth))continue;
        Static.tube(base-up*d.bury,base+up*d.height,d.width*.1,d.width*.04,bark,10);
        for(double sign:{-1.,1.})Static.tube(base+up*19,base+right*(d.width*.23*sign)-up*5,d.width*.086,2,bark,8);
        for(int i=0;i<11;++i)
        {
            double u=i*.57;
            Static.oval(base+up*(d.height*(.81+.08*std::sin(3*u)))+right*(d.width*.31*std::cos(u)),
                {d.width*.21,17,d.height*.13},jade.tint(.87+.22*std::sin(u*6)),10,7);
        }
    }
}
for(auto* batch:PalmBatches)if(batch)batch->RegisterComponent();
for(size_t i=1;i<c.profile.size();++i)
{
    auto a=c.profile[i-1],b=c.profile[i];
    if(a.x!=b.x || a.z==b.z)continue;
    double lo=std::min(a.z,b.z),hi=std::max(a.z,b.z);
    bedrock.box({a.x,0,(lo+hi)*.5},{1,96,hi-lo},bark);
}
// Cut the cliff into solid bands, keeping the upper route over the cave.
if(!c.caves.empty())
{
    std::vector<const Gale::Course::Cavern*> spans;
    for(double u=-512;u<c.finish+512;u+=4)
    {
        double v=u+4,mid=u+2;
        if(!c.carved(mid)||c.openSpan(mid))continue;
        spans.clear();
        for(auto& cave:c.caves)if(cave.spans(mid)&&cave.height(mid)<=c.ground(mid))spans.push_back(&cave);
        std::sort(spans.begin(),spans.end(),[&](auto a,auto b){return a->height(mid)>b->height(mid);});
        double l=c.ground(u),r=c.ground(std::nextafter(v,u));
        // Close exposed ends where a cliff meets a chamber or a vertical shaft.
        auto endWall=[&](double at,double outside,double surface){
            if(c.carved(outside))return;
            Vec p{at,-48,surface},q{at,64,surface};
            bedrock.quad(p,q,q-up*1200,p-up*1200,bark);
        };
        endWall(u,u-2,l);endWall(v,v+2,r);
        auto rockBand=[&](double lowL,double lowR){
            Vec p{u,-48,l},q{v,-48,r},a{u,-48,lowL},b{v,-48,lowR},back{0,102,0};
            bedrock.quad(a,b,q,p,bark);
            Static.quad(p,q,q+back,p+back,leaf);
            Static.quad(p-up*4+front,q-up*4+front,q+front,p+front,leaf);
            Static.quad(a+back,b+back,b,a,bark);
            auto emptyNext=[&](double at,double height){
                auto* space=c.corridor(at,height);
                return space && space->height(at)<height && space->height(at)+space->headroom(at)>height;
            };
            if(emptyNext(u-2,(lowL+l)*.5))bedrock.quad(a,p,p+back,a+back,bark);
            if(emptyNext(v+2,(lowR+r)*.5))bedrock.quad(b,b+back,q+back,q,bark);
        };
        for(auto* cave:spans)
        {
            double a=cave->height(u),b=cave->height(v),hl=cave->headroom(u),hr=cave->headroom(v);
            if(a+b>=l+r+.01)continue;
            if(a+b+hl+hr<l+r)
            {
                rockBand(std::min(l,a+hl),std::min(r,b+hr));
                Vec p{u,160,a-24},q{v,160,b-24};
                Static.quad(p,q,q+up*(hr+32),p+up*(hl+32),Paint{0x271e28}.tint(.9+.12*std::sin(u*.082)));
            }
            l=a;r=b;
        }
        rockBand(std::min(-1000.,l-32),std::min(-1000.,r-32));
    }
}
