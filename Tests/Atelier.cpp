#include "../Source/Gale/Run.h"
#include "../Source/Gale/Atelier.h"
#include "../Source/Gale/Series.h"
#include <cassert>
#include <fstream>
#include <iostream>
int main(){
    using namespace Gale;
    // Fixed-frame replays. L/W/R hold jump, l/w/r release it, d ducks.
    // A/B/C press jump while steering left, neutral or right.
    auto mineRun=[](int act,const char* keys){
        std::ifstream input("Intermediate/Checks/MCZ"+std::to_string(act)+".track");
        std::ostringstream data;data<<input.rdbuf();
        Course zone;
        assert(atelier(data.str(),zone) && zone.mine());
        assert(zone.posts.size()==(act==1?3:4));
        // Include the perspective offset of the near edge in the clearance.
        for(auto ring:zone.trail)for(const auto& wall:zone.decks)if(wall.type==30){
            double l=std::max(wall.left,ring.x-28),r=std::min(wall.right,ring.x+28);
            if(l>=r)continue;
            double top=std::max(wall.height(l,0,0),wall.height(r,0,0));
            double base=std::min(wall.baseAt(l),wall.baseAt(r));
            assert(top<=ring.z-14.99 || base>=ring.z+21.99);
        }
        assert(zone.fernModes.size()==(act==1?6:8));
        int bridges=0,crates=0;
        for(size_t j=0;j<zone.decks.size();++j){
            auto& d=zone.decks[j];
            if(d.type==MineCrate){
                ++crates;
                assert(d.solid() && d.depth()==64 && d.right-d.left==64);
                for(int t=1;t<=384;t++){
                    auto a=d.crateOffset(t-1),b=d.crateOffset(t);
                    assert(std::abs(a.x-b.x)+std::abs(a.z-b.z)==1);
                }
                assert(d.shift(384)==d.shift(0));
            }
            if(d.type!=MineGate && d.type!=MineHatch)continue;
            ++bridges;
            Run pull;pull.start(zone);
            size_t i=0;
            while(i<zone.swings.size() && (zone.swings[i].x<d.left || zone.swings[i].x>d.right))++i;
            assert(i<zone.swings.size() && !pull.hiddenDeck(j));
            auto tip=pull.grip(i);
            pull.x=tip.x;pull.z=tip.z-36;pull.grounded=false;
            for(int t=0;t<=88;t++){
                ++pull.ticks;
                assert(pull.swingStep({}) && pull.x==tip.x && pull.z==tip.z-36-2*t);
            }
            assert(pull.swingStep({1,false,true,true}) && pull.swing<0 && pull.vz>0);
            for(int t=0;t<90;t++){++pull.ticks;pull.swingStep({});}
            assert(pull.hiddenDeck(j) && pull.grip(i).z==tip.z);
            for(size_t k=0;k<zone.decks.size();k++)if(k!=j)assert(pull.trigger[k]<0);
            if(d.type==MineGate){
                pull.attack=false;pull.x=d.right-17;pull.z=d.a+30;pull.vx=12;
                pull.solidContacts(d.right-29,pull.z,false);
                assert(pull.x==d.right-25 && pull.vx==0);
            }
        }
        // Probe both faces of an isolated moving crate, including lateral push.
        Run box;
        Course room;room.profile={{0,0},{512,0}};
        room.decks.push_back({200,264,100,100,MineCrate,64,0,1});
        box.start(room);box.ticks=1;box.z=48;
        box.x=193;box.vx=6;box.solidContacts(187,48,false);
        assert(box.x==192 && box.vx==0);
        box.x=273;box.vx=0;box.solidContacts(273,48,false);
        assert(box.x==274);
        assert(crates==(act==1?6:9) && bridges==(act==1?4:2));
        Run game;game.start(std::move(zone));
        std::istringstream route(keys);
        char key;int count;
        while(route>>key>>count){
            int dir=key=='A'||key=='L'||key=='l'?-1:key=='C'||key=='R'||key=='r'?1:0;
            for(int frame=0;frame<count;++frame)
                game.step({dir,key=='d',key>='A'&&key<='Z',key>='A'&&key<='C'});
        }
        assert(game.won && game.lives==3 && game.guardianHits==(act==1?0:8));
        std::cout<<"Mystic Cave "<<act<<" complete replay OK\n";
    };
    mineRun(1,
            "R1 C1 R60 C1 R53 r9 R19 C1 R14 r63 C1 R4 r24 R6 C1 R16 r18 C1 R24 l11 r9 R12 C1 R25 r23 R3 C1 R13 "
            "l19 r10 R6 C1 R34 r19 R4 l7 L9 R17 r15 C1 R26 r20 R14 C1 R22 r21 R12 C1 R6 l20 r6 R15 r12 C1 R1 "
            "C1 R10 r10 R34 r33 C1 R30 r43 R35 r23 C1 R20 l15 L5 A1 L1 R23 r60 R4 C1 R19 r29 R9 l11 r3 R8 C1 "
            "R39 C1 R49 d11 B1 W25 R16 C1 R55 C1 R25 r16 R8 C1 R17 r6 R27 C1 R55 C1 R55 C1 R34 r13 R1 C1 R13 "
            "l12 L9 R22 r4 R5 C1 R22 d12 W12 r12 R6 C1 R9 r89 B1 W29 R19 C1 R21 r33 C1 R46 r4 C1 R26 d22 W23 "
            "R23 C1 R13 r4 R38 C1 R38 r40 C1 R4 r18 R7 r36 C1 R4 r3 R33 r2 C1 R36 ");
    mineRun(2,
            "R1 C1 R36 r4 R20 C1 R13 r124 R2 C1 R49 d6 W5 B1 W31 R17 C1 R20 r18 R16 r116 d6 B1 W18 d3 W28 B1 "
            "r89 R21 l4 L18 R22 l22 r5 R12 C1 R5 l12 L5 R28 C1 R34 r17 R14 d23 W1 B1 W18 r9 R13 C1 R1 r81 R18 "
            "C1 R28 r22 R5 r7 R6 C1 R23 r36 d20 B1 W20 r12 R14 C1 R6 r66 C1 R16 r32 C1 R1 r2 R32 l1 L2 A1 L6 "
            "R10 r4 R35 r19 C1 R22 d27 B1 W1 d25 W13 d10 B1 W17 l21 r17 R4 r33 C1 R7 r1 R30 C1 R4 l20 r13 C1 "
            "R38 r21 R3 l18 r10 C1 R7 l22 r20 R2 r42 C1 R45 r64 C1 R12 r30 l14 r7 C1 R6 r2 R30 C1 R10 r41 l8 "
            "L24 r15 C1 R37 l4 L24 r6 R34 W24 R15 C1 R19 d37 W3 r15 C1 R6 d8 W20 l12 A1 L28 r27 ");
    {
        std::ifstream input("Intermediate/Checks/Feedback.track");
        std::ostringstream data;data<<input.rdbuf();
        Course zone;
        assert(atelier(data.str(),zone));
        assert(zone.cameraX(0,120)==120 && zone.cameraX(800,120)==680);
        assert(zone.traps.size()==1);
        auto trap=zone.traps.front();
        assert(trap.touches(500,0,32,0) && !trap.touches(500,0,32,90));
        assert(!trap.touches(460,0,32,0));
        zone.boxes={{100,16}};
        Run game;game.start(zone);
        game.x=80;game.z=0;game.attack=true;
        game.solidContacts(74,0,false);
        assert(game.opened[0]);
        game.start(zone);game.x=212;game.z=65;game.grounded=false;game.vz=-2;
        game.step({});
        int pieces=0;
        for(size_t i=0;i<zone.decks.size();++i)if(zone.decks[i].fracture){
            assert(game.trigger[i]>=0);
            ++pieces;
        }
        assert(pieces>=6);
    }
    {
        std::ifstream input("Intermediate/Checks/Marble.track");
        std::ostringstream data;data<<input.rdbuf();
        Course zone;
        assert(atelier(data.str(),zone) && zone.marble());
        Run game;game.start(zone);
        // Replay with normal acceleration, no teleporting or immunity.
        int nextJump=0, jumps[]={340,508,680,4010},hold=0;
        bool pressed=false,chased=false;
        for(int tick=0;tick<1500 && !game.won;++tick){
            bool jump=nextJump<4 && game.grounded && game.x>=jumps[nextJump];
            if(jump){++nextJump;hold=40;}
            game.step({1,false,hold-->0,jump});
            assert(!game.stun && game.lives==3);
            for(auto& f:game.map.forge){
                if(f.kind==ForgeKind::Plate && f.active)pressed=true;
                if(f.kind==ForgeKind::Surge && f.active && f.pos>f.x+128)chased=true;
            }
        }
        assert(pressed && chased && game.won);
        game.restart();
        for(auto& f:game.map.forge){
            assert(!f.active && f.pos==f.x);
            if(f.kind==ForgeKind::Disc && !f.setting){
                game.x=f.x+f.w/2;game.z=f.y;game.support=f.deck;game.grounded=true;
                double last=f.y,largestDrop=0;
                for(int i=0;i<240;++i){
                    game.step({});
                    assert(game.support==f.deck && game.z==f.top && game.lives==3);
                    largestDrop=std::max(largestDrop,last-game.z);last=game.z;
                }
                assert(largestDrop>8);
                game.support=-1;game.z=f.top-46;assert(game.forgeHit(game.z+38));
                break;
            }
        }
        game.restart();
        // Push from the right, with no switch contact. The locked press stays down.
        game.x=1537;game.z=0;game.grounded=true;
        for(int i=0;i<42;++i)game.step({-1});
        for(auto& f:game.map.forge){
            if(f.kind==ForgeKind::Cube)assert(f.pos<f.x-20);
            if(f.kind==ForgeKind::Disc && f.setting)assert(f.top==f.y);
            if(f.kind==ForgeKind::Jet){
                assert(f.active && f.top>f.y);
                game.x=f.x+f.w*.5;game.z=f.top;
                assert(game.forgeHit(game.z+38));
            }
        }
        game.restart();
        game.x=3468;game.z=0;game.step({});
        for(int i=0;i<50 && game.lives==3;++i)game.step({});
        assert(game.lives==2 && game.x==zone.spawn.x);
        for(auto& f:game.map.forge)assert(!f.active && f.pos==f.x);
        std::cout<<"Marble Vale: full run, puzzle, press, lava chase and reset OK\n";
    }
    {
        std::ifstream input("Intermediate/Checks/MZ1.track");
        std::ostringstream data;data<<input.rdbuf();
        Course zone;
        assert(atelier(data.str(),zone) && zone.marble() && zone.trail.size()==62);
        Run game;game.start(zone);
        // Lava is a one-way floor. Recover from the impulse, walk during
        // immunity and lose a life on the next contact without rings.
        game.x=3370;game.z=-810;game.vz=-6;game.grounded=false;game.rings=8;
        for(int i=0;i<10 && !game.stun;++i) game.step({});
        assert(game.stun && !game.rings && game.vz>0 && game.z==-832);
        for(int i=0;i<70;++i){
            game.step({});
            assert(game.z>=-832 && game.lives==3);
        }
        assert(game.grounded && game.z==-832);
        double startX=game.x;
        for(int i=0;i<24;++i)game.step({1});
        assert(game.x>startX && game.z==-832);
        game.rings=0;game.shield=0;game.step({});
        assert(game.lives==2);
        game.restart();
        assert(zone.foes[0].kind==Kind::Caterpillar && zone.foes[8].kind==Kind::Bat);
        game.x=2610;game.z=-352;
        bool dives=false,flies=false,returns=false;
        for(int n=1;n<360;++n){
            game.ticks=n;game.stepForge({});game.patrol();
            auto& bat=game.patrols[8];
            dives|=bat.steps==1;flies|=bat.steps==2;
            returns|=flies && bat.steps==0 && bat.z==-240;
            auto& worm=game.patrols[0];
            bool floor=false;
            for(size_t j=0;j<game.map.decks.size();++j){
                auto& d=game.map.decks[j];
                if(worm.x>=d.left && worm.x<=d.right && std::abs(game.deckTop(j,worm.x)+9-worm.z)<.01) floor=true;
            }
            assert(worm.active && floor);
        }
        assert(dives && flies && returns);
        auto& worm=game.patrols[3];
        game.attack=true;game.z=worm.z;game.x=worm.x;
        assert(game.wormSpikes(3));
        game.x+=worm.direction*21;
        assert(!game.wormSpikes(3) && game.hitsFoe(3));
        game.restart();
        // R/L run to an X coordinate. Lowercase commands last a fixed number
        // of frames. J sets jump duration for the next command.
        auto replay=[](Run& game,std::istringstream route,auto observe){
            char cmd;
            int n,hold=0;
            while(!game.won && route>>cmd>>n){
                if(cmd=='J'){hold=n;continue;}
                int dir=cmd=='w'?0:cmd=='L'||cmd=='l'?-1:1;
                bool target=cmd=='R'||cmd=='L';
                for(int i=0;i<(target?800:n) && !game.won;++i){
                    game.step({dir,false,hold>0,hold>0 && i==0});
                    if(hold>0)--hold;
                    assert(game.lives==3 && !game.stun);
                    observe(game);
                    if(target && dir*(game.x-n)>=0)break;
                }
            }
            assert(game.won);
        };
        std::istringstream route(
            "R455 J42 R762 J42 R923 J42 r65 J42 R1270 J42 R1368 l23 r97 J42 R1600 J42 R1830 J42 "
            "R2620 J42 R2870 J42 R3080 J42 R3330 J42 r138 "
            "l154 J4 l63 J4 l63 J4 l63 J1 l70 J5 l70 J17 l50 J2 l52 r189 w22 J2 w78 l65 r120 L2640 w477 "
            "R3015 r15 l14 w286 r11 J40 r70 w40 J5 R4035 J35 r21 l14 w180 r96 "
            "J38 w220 J35 l64 J38 l33 w112 r51 l5 w10 J40 w93 r17 J7 R4252 J20 r63 "
            "J32 r57 J40 R4689 J40 r102 J40 R5270 J40 R5530 J40 r280");
        bool plate=false;
        replay(game,std::move(route),[&](const Run& state){
            for(const auto& f:state.map.forge)
                if(f.kind==ForgeKind::Plate && f.active)plate=true;
        });
        assert(plate && game.respawn==2688);
        std::cout<<"S1E3 Marble Zone: complete Act 1 replay OK\n";

        std::ifstream act2("Intermediate/Checks/MZ2.track");
        std::ostringstream stream;stream<<act2.rdbuf();
        Course second;
        assert(atelier(stream.str(),second) && second.marble() && second.trail.size()==55);
        game.start(second);
        bool chased=false,stars=false;
        std::vector<bool> ridden(second.decks.size());
        replay(game,std::istringstream(
            "R170 J2 R390 J1 R696 J42 r110 J7 r110 r25 l62 J3 L1296 J36 L1056 J1 l108 r150 "
            "R1368 J3 r80 R1678 J32 r88 J28 R2156 J38 r85 J6 r50 J1 l10 w20 r15 J6 r52 J34 "
            "R3380 J38 r84 J36 r62 J30 r75 l10 J30 l54 J37 l62 r8 w218 J35 l72 J30 l85 l18 J5 "
            "l45 J1 l62 l25 w210 J40 r120 J42 r51 J10 r65 J42 r65 J40 r74 J40 r57 J4 r52 J40 "
            "r73 J37 r116 J20 r127 w140 l54 J2 l106 J8 l45 r145 R4800 J30 r75 J20 r75 r40 J38 "
            "r70 w183 J38 l50 r5 w148 J36 r112 J40 r70 J42 r124 J40 r80 J40 r75 J40 r80 J32 "
            "r180"),[&](const Run& state){
            for(const auto& f:state.map.forge)
                if(f.kind==ForgeKind::Surge && f.active && f.pos>f.x+300)chased=true;
            if(state.support>=0 && state.map.decks[state.support].type==6)ridden[state.support]=true;
            stars|=state.invincible>0;
        });
        assert(chased && stars && std::count(ridden.begin(),ridden.end(),true)==4);
        std::cout<<"S1E4 Marble Zone: lava chase, four pendulums and complete Act 2 replay OK\n";
    }
    Series series;
    assert(series.read("b\na_1 play\nb_1 play\nc_1 draft\nd_1 play\n"));
    assert(series.index(series.selected)==1 && series.next(false,0)==0);
    series.current="a";
    assert(series.next(false,0)==1);
    series.current="b";
    assert(series.next(true,22)==3);
    series.current="d";
    assert(series.next(false,0)==0);
    for(unsigned n=0;n<60;++n){
        std::vector<std::string> round;
        for(int i=0;i<3;++i){
            round.push_back(series.current);
            int next=series.next(true,n+i);
            assert(next>=0 && next!=2 && series.levels[next].id!=series.current);
            series.current=series.levels[next].id;
        }
        assert(round[0]!=round[1] && round[1]!=round[2] && round[0]!=round[2]);
    }
    series.current="b";
    assert(series.read("b\nd_2 play\nb_3 play\na_1 play\n") && series.next(false,0)==2);
    assert(!series.read("bad\n../bad_1 play\n"));
    assert(series.read("a\na_1 play\n"));
    series.current="a";
    assert(series.next(true,1)==-1 && series.next(false,1)==0);
    // A previous publication used the same grip coordinates for every model.
    Course rooted;
    assert(atelier("Atelier1 0 1200\nground 0 0 0 0 0 0 0 0\nground 1200 0 0 0 0 0 0 0\n"
        "block 100 120 200 40 14 14 31 0\ndecor 200 147 100 200 2 -1 1 3\n"
        "bot 228 254 96 0 8 0 1 -1\ndecor 200 5 100 200 2 -1 0 2\nend",rooted));
    auto& palm=rooted.decorations[0];
    assert(palm.z==140 && palm.oneWay && palm.bury>0 && palm.bury<14);
    assert(rooted.decorations[1].z==0 && !rooted.decorations[1].oneWay);
    assert(rooted.foes[0].hanging && rooted.guards[0]==palm.monkey().x && rooted.foes[0].z==227);
    Course original=jungleCourse(),copy;
    std::ifstream palms("Intermediate/Checks/PalmGrove.track");
    std::ostringstream grove;grove<<palms.rdbuf();
    assert(atelier(grove.str(),copy) && copy.decorations.size()==3);
    for(int i=0;i<3;++i)assert(copy.decorations[i].model==i+1 && copy.decorations[i].layer==-1);
    std::ifstream file("Intermediate/Checks/Island.track");
    std::ostringstream data;data<<file.rdbuf();
    assert(atelier(data.str(),copy));
    assert(copy.passages.size()==4 && copy.profile.size()==original.profile.size());
    assert(copy.decks.size()==original.decks.size() && copy.boxes.size()==original.boxes.size());
    assert(copy.guards.size()==original.guards.size() && copy.trail.size()==original.trail.size());
    for(int x=0;x<copy.finish;++x)assert(std::abs(copy.ground(x)-original.ground(x))<.001);
    for(auto& d:original.decks) {
        auto same=[&](auto q){return q.left==d.left && q.right==d.right && q.type==d.type &&
          std::abs(d.height(d.left,42,0)-q.height(q.left,42,0))<.001 &&
          std::abs(d.height(d.right,42,0)-q.height(q.right,42,0))<.001;};
        assert(std::any_of(copy.decks.begin(),copy.decks.end(),same));
    }
    assert(!atelier("Atelier1 0 2048\nend",copy) && copy.jungle);
    std::ifstream test("Intermediate/Checks/Sandbox.track");
    std::ostringstream src;src<<test.rdbuf();
    Run r;
    assert(atelier(src.str(),copy));
    r.start(copy);
    for(int i=0;i<80;i++){
        r.patrol();
        assert(r.guard(0).x==120 && r.guard(0).z==16);
        assert(r.guard(1).x==280+(i+1)*2);
        auto p=r.guard(2);
        assert(p.x>=350 && p.x<=450 && std::abs(p.z-copy.ground(p.x)-16)<.1);
        assert(r.guard(3).z==200 && r.guard(3).x>=500 && r.guard(3).x<=600);
    }
    r.x=675;r.z=0;r.vx=6;
    for(int i=0;i<60;++i) r.move({1});
    assert(r.x<=696);
    r.restart();r.x=800;r.vx=6;
    for(int i=0;i<27;++i) r.move({1});
    assert(r.z>72 && r.vz>0);
    r.restart();r.x=1200;r.z=0;r.vx=7;
    for(int i=0;i<160&&!r.completed;++i)r.move({1});
    assert(r.completed);
    r.restart();r.x=1598;r.vx=6;r.move({1});
    assert(r.passageIndex==0);
    for(int i=0;i<160&&r.passageIndex>=0;++i)r.move({1});
    assert(r.passageIndex==-1 && r.x==1984);
    r.restart();r.x=2160;r.z=64;r.support=2;
    for(int i=0;i<60;++i)r.step({});
    assert(std::abs(r.x-2280)<.1 && std::abs(r.z-144)<.1);
    r.restart();r.x=copy.finish-1;r.vx=6;r.step({1});
    assert(r.won);
    std::ifstream layers("Intermediate/Checks/StudioTest.track");
    std::ostringstream buf;buf<<layers.rdbuf();
    assert(atelier(buf.str(),copy));
    assert(copy.caves.size()==1 && copy.decorations.size()==2);
    assert(copy.ground(1200)>49 && copy.ground(1600)<-49);
    assert(copy.decks.front().height(2200,0,0)==132);
    assert(copy.lane(400,0)==0 && copy.lane(400,-160)==-160);
    r.start(copy);r.x=400;r.z=-160;r.grounded=false;r.vz=12;
    for(int j=0;j<20;++j){r.step({});assert(r.z<=-94);}
    r.restart();r.x=400;r.z=0;r.vx=5;
    for(int j=0;j<10;++j){r.step({1});assert(r.z==0);}
    r.restart();r.x=40;r.vx=6;
    bool under=false;
    for(int j=0;j<240 && r.x<770;++j){
        r.step({1});
        if(r.x>340 && r.x<460 && r.z<-140)under=true;
    }
    assert(under && r.x>=770 && std::abs(r.z)<2);
    std::ifstream contours("Intermediate/Checks/ContourTest.track");
    std::ostringstream track;track<<contours.rdbuf();
    assert(atelier(track.str(),copy));
    assert(copy.ground(1199)==0 && copy.ground(1200)==96);
    assert(copy.lane(416,0)==0 && copy.lane(416,-192)==-192 && copy.lane(704,0)==-192);
    assert(copy.lane(1000,-200)==-212);
    assert(copy.decorations.front().mounted && copy.guards.front()==156 && copy.foes.front().z==107);
    assert(copy.decks.front().right-copy.decks.front().left==176);
    r.start(copy);r.x=704;
    for(int j=0;j<90;++j)r.step({});
    assert(r.z==-192);
    for(int j=0;j<200;++j)r.step({-1});
    assert(r.x>=120 && r.x<140 && r.z==-192);
    r.restart();r.x=40;r.z=26;r.step({});assert(r.grounded && r.z==26 && !r.vx);
    r.restart();r.x=68;r.vx=-6;r.step({-1});assert(r.vx>11 && r.vz==0);
    r.restart();r.x=26;r.vx=6;r.step({1});assert(r.x<=29 && !r.vx);
    r.restart();r.x=320;r.step({});assert(r.vx<-8 && r.vz>8);
    r.restart();r.x=1196;r.vx=6;r.step({1});assert(r.x<1200 && r.z==0);
    r.restart();r.x=1900;r.z=96;r.step({});assert(!r.won && !r.poleReady());
    r.x=r.guardian().x;r.z=r.guardian().z-18;r.attack=true;r.updateGuardian();
    assert(r.guardianFall==1 && !r.poleReady());
    for(int j=0;j<44;++j)r.updateGuardian();
    assert(r.poleReady());
    r.x=1900;r.z=96;r.step({});assert(r.won);
    r.restart();assert(!r.poleReady());
    copy.goalMode=1;r.start(copy);r.x=copy.finish;r.z=96;r.step({});assert(!r.won);
    copy.goalMode=2;r.start(copy);r.x=1900;r.z=96;r.step({});assert(r.won);
    std::ifstream supports("Intermediate/Checks/Supports.track");
    std::ostringstream supportData;supportData<<supports.rdbuf();
    assert(atelier(supportData.str(),copy));
    assert(copy.decks[2].radius==-1 && copy.decks[3].radius==1);
    assert(copy.decks[4].depth()==96 && copy.decks[4].underside(280)==184);
    r.start(copy);r.trigger[2]=r.trigger[3]=0;r.ticks=59;assert(r.fallTime(2,544)<0 && r.fallTime(3,696)<0);r.ticks=60;
    assert(r.fallTime(2,448)<0 && r.fallTime(2,544)>=0);
    assert(r.fallTime(3,696)>=0 && r.fallTime(3,792)<0);
    std::ifstream devices("Intermediate/Checks/Devices.track");
    std::ostringstream deviceData;deviceData<<devices.rdbuf();
    assert(atelier(deviceData.str(),copy));
    assert(copy.forest() && !copy.jungle && !copy.scorched(9999));
    copy.environment=2;assert(copy.scorched(0) && !copy.jungle);
    copy.environment=3;assert(copy.meadow() && !copy.forest() && !copy.scorched(9999));
    copy.environment=1;
    r.start(copy);r.x=120;r.z=-320;assert(r.submerged());
    r.z=-425;assert(!r.submerged());r.z=-200;assert(!r.submerged());
    r.x=90;r.z=-320;assert(!r.submerged());
    assert(copy.decks.size()==10 && copy.fireBoss && copy.ceilingSpikes.size()==1);
    r.x=440;r.z=r.deckTop(2,440);r.support=2;r.grounded=true;
    double initial=r.z;r.step({});assert(r.z<initial && r.support==2);
    r.step({0,false,true,true});assert(!r.grounded && r.vz>0);
    for(int j=0;j<90 && !r.grounded;++j)r.step({0,false,true,false});
    assert(r.grounded && r.z>initial && r.support>=0);
    r.restart();r.x=440;r.z=r.deckTop(1,440);r.support=1;r.grounded=true;
    for(int j=0;j<600 && r.z<208;++j)r.step({0,false,true,r.grounded});
    assert(r.z>=208);
    r.restart();r.x=1000;r.z=-318;r.grounded=false;r.vz=4;r.rings=3;r.step({});
    assert(r.rings==0);
    r.restart();r.x=1400;for(int j=0;j<44;++j)r.updateGuardian();
    assert(r.shots.size()==3);
    std::cout<<"Gale Studio: pools, falling logs, ceiling spikes and Fire Breather OK\n";
    std::ifstream blocks("Intermediate/Checks/Blocks.track");
    std::ostringstream blockData;blockData<<blocks.rdbuf();
    assert(atelier(blockData.str(),copy) && copy.blocks && copy.spawn.x==0);
    for(int dir:{-1,0,1}){
        r.start(copy);r.x=dir==0?48:dir>0?-26:138;r.vx=dir*2.5;
        r.step({});
        for(int tick=0;tick<75;++tick){
            r.step({tick<12?dir:0,false,true,tick==0});
            if(tick==16)r.vx=0;
        }
        assert(r.grounded && r.z==64);
    }
    r.restart();r.x=175;r.step({});r.step({0,false,true,true});
    for(int i=0;i<35;++i){r.step({0,false,true,false});assert(r.z<=36.1);}
    r.restart();r.x=187;r.step({});r.vx=6;
    double peak=0;
    for(int i=0;i<90 && r.x<420;++i){r.step({1});peak=std::max(peak,r.z);}
    assert(peak>39 && r.x>=420);
    r.restart();r.x=464;r.z=-255;r.vz=-4;r.rings=50;r.invincible=100;r.barrier=true;r.step({});
    assert(r.lives==2 && !r.rings && r.x==0 && r.z==0);
    r.restart();r.x=500;r.z=-30;r.vz=-4;r.shield=120;r.step({});assert(r.lives==2);
    r.restart();r.x=920;r.z=-60;
    for(int j=0;j<90;++j)r.step({-1});
    assert(r.z==-100 && r.x>=839 && r.x<845);
    std::ifstream pins("Intermediate/Checks/Pinned.track");
    std::ostringstream pinData;pinData<<pins.rdbuf();
    assert(atelier(pinData.str(),copy));
    assert(copy.spikes.at(0).width==72 && copy.spikes[0].z==-224 && copy.spikes[0].height==64);
    assert(copy.ceilingSpikes.at(0).height==80 && copy.ceilingSpikes[0].width==60);
    r.start(copy);r.x=1300;r.z=-200;
    for(int tick=0;tick<=75;++tick)r.patrol();
    assert(r.patrols[0].x==1300 && std::abs(r.patrols[0].z)<.001);
    for(double speed:{0.,6.,14.}){
        r.restart();r.x=744;r.z=64;r.grounded=true;r.vx=speed;
        for(int tick=0;tick<220 && r.x<825;++tick){
            double feet=r.z;r.step({1});assert(std::abs(r.z-feet)<18);
        }
        if(speed==0){assert(r.x<824 && r.z<200);continue;}
        assert(r.x>=825);
        if(speed>7)assert(!r.grounded && r.z>200 && r.vz>6);
        else assert(r.grounded && r.z==200);
    }
    for(double wall:{202.,258.,456.}){
        int dir=wall==202?1:-1;
        r.restart();r.x=wall-dir*20;r.z=-172;r.grounded=false;r.vx=dir*6;r.vz=5;r.attack=true;
        for(int tick=0;tick<18;++tick){
            r.step({dir,false,true,false});
            double edgeX=wall==202?202+(-48-r.z-28)*2/146:
                wall==258?257+(-48-r.z)/146:448+(64-r.z)/32;
            assert((r.x-edgeX)*dir<=-6.5 && r.z<-48);
        }
    }
    for(double at:{230.,430.}){
        r.restart();r.x=at;r.z=-256;r.grounded=true;
        for(int tick=0;tick<30;++tick){
            r.step({0,false,true,tick==0});assert(r.z<=-220);
        }
    }
    std::ifstream banks("Intermediate/Checks/Banks.track");
    std::ostringstream bankData;bankData<<banks.rdbuf();
    assert(atelier(bankData.str(),copy));
    for(int dir:{1,-1})for(int shape:{0,1})for(double speed:{1.,6.,8.5,12.}){
        double start=(dir==1?100:600)+shape*800;
        r.start(copy);r.x=start;r.z=0;r.step({});
        r.vx=dir*speed;r.rolling=speed>6;
        bool returned=false;
        double peak=0;
        for(int tick=0;tick<200 && (r.x-start)*dir<125;++tick){
            r.step({dir});
            peak=std::max(peak,r.z);
            if(r.vx*dir<-.25) {returned=true;break;}
        }
        if(speed==1)assert(returned && peak<176);
        else assert(!returned && peak>=175 && (r.x-start)*dir>=125);
    }
    std::ifstream spiral("Intermediate/Checks/Spiral.track");
    std::ostringstream twist;twist<<spiral.rdbuf();
    assert(atelier(twist.str(),copy) && copy.cameraMode==2);
    for(int at=232;at<304;++at)assert(copy.ground(at+1)>=copy.ground(at));
    for(double speed:{1.,6.,14.}){
        r.start(copy);r.x=232;r.z=-248;r.vx=speed;r.grounded=true;
        double launch=0;
        for(int i=0;i<180 && r.x<310;++i){r.step({1});launch=std::max(launch,r.vz);}
        assert(r.x>=310 && (speed<3 || launch>4));
    }
    for(int dir:{-1,1}){
        r.start(copy);r.x=dir>0?570:982;r.z=-197;r.vx=dir*6;r.grounded=true;
        double peak=-197,depth=0;
        for(int i=0;i<75;++i){
            r.step({dir});peak=std::max(peak,r.z);depth=std::max(depth,std::abs(r.treeDepth()));
        }
        assert(peak>-54 && depth>71 && r.corkIndex<0 && r.grounded && r.z==-197);
    }
    std::ifstream routes("Intermediate/Checks/Routes.track");
    std::ostringstream data5;data5<<routes.rdbuf();
    assert(atelier(data5.str(),copy) && copy.decks.empty() && copy.loops.at(0).count==2);
    // A single configured path must also accept the exit as an entrance.
    copy.loops[0].count=1;
    for(int dir:{-1,1}){
        r.start(copy);r.x=400-dir*130;r.vx=dir*6;
        for(int i=0;i<140 && !r.completed;++i)r.step({dir});
        assert(r.completed && r.loop<0 && std::abs(r.x-400-dir*100)<.01 && std::abs(r.z)<.01);
    }
    for(double speed:{5.,12.}){
        r.start(copy);r.x=900;r.z=-279;r.vx=speed;r.rolling=speed>7;
        bool launched=false;double peak=-279;
        for(int i=0;i<160;++i){
            r.step({launched?0:1});peak=std::max(peak,r.z);
            if(r.vz>6){launched=true;assert(std::abs(r.vx)<.01);}
        }
        assert(speed<7 ? !launched && peak<-168 : launched && peak>0 && r.z<-160);
    }
    // A steep sloped continuation is part of the pipe, even on older
    // tracks with no exported tangent. Entry speed alone determines height.
    Course bank;
    assert(atelier("Atelier1 0 1700\nground 0 0 0 0 0 0 0 0\nground 500 0 0 0 0 0 0 0\n"
        "ground 560 25 0 0 0 0 0 0\nground 578 69 0 0 0 0 0 0\nground 580 80 0 0 0 0 0 0\n"
        "ground 588 144 0 0 0 0 0 0\nground 1700 144 0 0 0 0 0 0\n"
        "fillet 500 0 80 80 0 0 0 0\nend",bank));
    for(double speed:{3.,5.,6.,10.}){
        double walkingPeak=0;
        for(bool roll:{false,true}){
            r.start(bank);r.x=500;r.vx=speed;r.rolling=roll;
            double peak=0;bool returned=false;
            for(int i=0;i<130;++i){
                r.step({1});peak=std::max(peak,r.z);
                returned|=r.vx<0 && r.x<500;
            }
            if(speed<6)assert(returned && peak<144 && std::abs(peak-speed*speed/.24)<.1);
            else assert(peak>144 && r.x>588);
            if(!roll)walkingPeak=peak;
            else assert(std::abs(peak-walkingPeak)<.01);
        }
    }
    std::ifstream edges("Intermediate/Checks/Edges.track");
    std::ostringstream edgeData;edgeData<<edges.rdbuf();
    assert(atelier(edgeData.str(),copy));
    for(double speed:{2.,6.,12.}){
        r.start(copy);r.x=587;r.z=47.74;r.vx=speed;r.rolling=speed>7;
        for(int tick=0;tick<15 && r.grounded;++tick)r.step({1});
        assert(!r.grounded && r.x>=601.91 && r.z>47 && r.vx>1 && std::abs(r.vz)<.1);
        for(int tick=0;tick<8;++tick)r.step({});
        assert(r.vz<0 && r.z<47);
    }
    r.start(copy);r.x=400;r.z=0;r.vx=12;r.rolling=true;
    for(int tick=0;tick<25 && r.grounded;++tick)r.step({1});
    assert(!r.grounded && r.vz>8 && r.vx>2 && r.x>516 && r.z>=47.73);
    for(int dir:{-1,1}){
        double pad=dir>0?900:1100;
        r.start(copy);r.x=pad+dir*27;r.z=-256;r.vx=-dir*6;r.step({-dir});
        assert(r.vx==dir*19 && r.springIndex>=0);
        r.start(copy);r.x=pad-dir*5;r.z=-224;r.vx=dir*6;
        for(int tick=0;tick<6;++tick){r.step({dir});assert(r.springIndex<0 && dir*r.vx>0);}
    }
    r.start(copy);
    r.map.pads={900};r.map.springZ={-130};r.map.springPower={12};r.map.padAngles={tau/2};
    r.x=900;r.z=-188;r.grounded=false;r.vz=6;r.step({0,false,true});
    assert(r.springIndex==0 && r.vz==-12);
    // A lower strip between connected top faces must not stop either
    // direction, even when a tapered wall ends under their common corner.
    copy.pads.clear();
    copy.decks={{200,300,45,20,30,150,125},
                {300,308,20,-105,30,125,0},
                {300,305,20,18.75,30,0,100},
                {305,390,18.75,-2.5,30,100,100}};
    for(int dir:{-1,1})for(double speed:{2.,6.,11.}){
        r.start(copy);
        r.support=dir>0?0:3;r.x=300-dir*30;r.z=r.deckTop(r.support,r.x);r.vx=dir*speed;
        for(int i=0;i<60 && dir*(r.x-300)<20;++i){
            r.step({dir});
            assert(r.grounded && r.vx*dir>0);
        }
        assert(dir*(r.x-300)>=20);
    }
    // A sagging bridge meets the short tapered end of a solid ledge.
    copy.decks={{294,454,-3,-3,1},{180,300,0,0,30,90,90},{300,300.4,0,-90,30,90,0}};
    r.start(copy);r.x=350;r.z=-3;r.support=0;r.vx=-5;
    for(int tick=0;tick<18;++tick)r.step({-1});
    assert(r.x<280 && r.grounded && r.z==0);
    // Old tracks can have a zero exit angle on a one-unit-wide riser.
    for(int dir:{-1,1}){
        std::ostringstream track;
        track<<"Atelier1 0 1700\n";
        auto point=[&](double x,double z){track<<"ground "<<850+dir*x<<" "<<z<<" 0 0 0 0 0 0\n";};
        point(-850,0);point(0,0);point(36,9);point(56,30);point(64,68);
        point(65,90);point(66,230);point(850,230);
        track<<"fillet "<<(dir>0?850:785)<<" 0 65 90 0 0 0 0\n"
             <<"spring "<<850-dir*145<<" 6 0 0 19 "<<dir*90<<" 0 0\nend";
        assert(atelier(track.str(),copy));
        r.start(copy);r.x=850-dir*118;r.z=0;r.vx=-dir*5;
        double peak=0;
        for(int tick=0;tick<80;++tick){r.step({-dir});peak=std::max(peak,r.z);}
        assert(peak>230);
    }
    std::cout<<"Gale Studio: cliff takeoff, bank launch and side spring contact OK\n";
    std::cout<<"Gale Studio: loop leads and quarter pipe momentum OK\n";
    std::cout<<"Gale Studio: tapered sides, ceilings, steep arcs, spike sizes and fish height OK\n";
    std::cout<<"Gale Studio: blocks, arc, alcove, one-way landings and death zones OK\n";
    std::cout<<"Gale Studio: contour entry, vertical walls, branches, lift width, directional springs and boss reward OK\n";
    std::cout<<"Gale Studio: curves, scenery, upper lane, cave traversal and headroom OK\n";
    std::cout<<"Gale Studio: island round trip, patrols, wall, ramp, loop, tunnel, lift and goal OK\n";
}
