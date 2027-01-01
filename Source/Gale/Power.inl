void AGaleMode::BuildPower()
{
    PowerFilm=nullptr;
    PowerQuad=nullptr;
    StarLight=nullptr;
    auto* material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CoastArt/M_Power.M_Power"));
    if(!material)return;
    PowerFilm=UMaterialInstanceDynamic::Create(material,this);
    Art::Mesh sheet;
    sheet.mapped=true;
    sheet.quad({-60,0,-60},{60,0,-60},{60,0,60},{-60,0,60},Art::ivory);
    for(auto& v:sheet.vertices){v.u=v.p.x/25.;v.v=v.p.z/25.;}
    PowerQuad=Model(sheet,false,PowerFilm);
    PowerQuad->SetCastShadow(false);
    PowerQuad->SetTranslucentSortPriority(5);
    StarLight=NewObject<UPointLightComponent>(Stage.Get());
    StarLight->SetupAttachment(Stage->GetRootComponent());
    StarLight->SetMobility(EComponentMobility::Movable);
    StarLight->bUseInverseSquaredFalloff=false;
    StarLight->SetAttenuationRadius(740);
    StarLight->SetLightFalloffExponent(2.f);
    StarLight->SetCastShadows(false);
    StarLight->RegisterComponent();
}

void AGaleMode::PresentPower(FVector Center,double Time)
{
    if(!PowerQuad)return;
    int style=Run.invincible?5:Run.barrier?(Run.element?Run.element:4):Run.shoes?3:Run.pickupTicks?6:0;
    PowerQuad->SetVisibility(style!=0);
    StarLight->SetVisibility(style==5);
    double pulse=Flashes?std::pow(.5+.5*std::cos(Time*13.+.55*std::sin(Time*7.)),4.):.22;
    V light=Center+At(25.*std::sin(Time*6.),23.*std::cos(Time*6.),-14);
    if(Magma){
        Magma->SetScalarParameterValue(TEXT("FlashPower"),style==5?.5+4.*pulse:0.);
        if(style==5){
            Magma->SetScalarParameterValue(TEXT("FlashX"),light.X/Unit);
            Magma->SetScalarParameterValue(TEXT("FlashZ"),light.Z/Unit);
        }
    }
    if(!style)return;
    if(style==5){
        StarLight->SetRelativeLocation(light);
        StarLight->SetLightColor(FLinearColor(1.f,.82f,.55f));
        StarLight->SetIntensity(1.f+8.f*pulse);
    }
    PowerQuad->SetRelativeLocation(Center+At(0,8,26));
    double squash=.065*Run.drift.z+.023*std::sin(5.*Time);
    PowerQuad->SetRelativeScale3D(V(1.-squash,1,1.+squash));
    PowerFilm->SetScalarParameterValue(TEXT("Clock"),Time);
    PowerFilm->SetScalarParameterValue(TEXT("Style"),style);
    PowerFilm->SetScalarParameterValue(TEXT("DriftX"),Run.drift.x);
    PowerFilm->SetScalarParameterValue(TEXT("DriftZ"),Run.drift.z);
    PowerFilm->SetScalarParameterValue(TEXT("Pulse"),pulse);
}
