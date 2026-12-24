# Gale

![Gale in Unreal Engine 5.6.1 – de robotkoerier bij de waterval op Sunbreak Coast](Preview/Weather-Sun.png)

Race als robotkoerier op één wiel langs tropische kliffen, spring over drones en bouw snelheid op voor de loopings. **Gale** is een 3D-sidescroller voor Windows met vier speelbare banen en een [lokale baaneditor](Baaneditor.html).

[Installatie](#installatie) · [Besturing](#de-eerste-rit) · [Baaneditor](#een-eigen-baan-maken) · [Tests](#code-en-verificatie)

**Let op bij lichtgevoeligheid** — De tweede baan bevat bliksemflitsen. Start met `-NoLightning` of druk in de eerste baan op **F** om ze uit te zetten.

## Vier banen langs de kust

De foto bovenaan toont **1 · Sunbreak Coast** op een zonnige zomermiddag. De beelden hieronder komen ook rechtstreeks uit Unreal Engine.

| 2 · Tideglass Run | 3 · Amberwood Falls | 4 · Frostline Bay |
|---|---|---|
| ![Slagregen en bliksem](Preview/Weather-Storm.png) | ![Herfstbomen bij de waterval](Preview/Weather-Autumn.png) | ![Sneeuw tussen de dennen](Preview/Weather-Winter.png) |
| Avondstorm met slagregen, harde wind en bliksem | Lage namiddagzon en dwarrelende herfstbladeren | Koud ochtendlicht en vallende sneeuw |

## Installatie

Je hebt **Unreal Engine 5.6** (getest met 5.6.1), Visual Studio met de workload **Game development with C++**, MSVC v143, de Windows SDK en [Git LFS](https://git-lfs.com/) nodig. Installeer Git LFS in de omgeving waarin je Git gebruikt. De Unreal-assets in Content nemen samen ongeveer 587 MiB in beslag.

### Project ophalen

Voer deze opdrachten uit in Git Bash, PowerShell of WSL. Kies in WSL een map op de Windows-schijf, bijvoorbeeld `/mnt/c/Games`, zodat de Unreal Editor rechtstreeks bij de bestanden kan.

```sh
git lfs install
git clone https://github.com/webstylecenter/gabe.git Gale
cd Gale
git lfs pull
```

De repository heet `gabe` en het Unreal-project heet `Gale.uproject`. De modellen en materialen zijn meegeleverd. Als je in Content kleine tekstbestanden ziet in plaats van Unreal-assets, voer dan `git lfs pull` uit voordat je de editor opent.

### Bouwen en spelen op Windows

1. Dubbelklik op **Start-Gale.bat**. Het script bouwt de editor voor Win64 en opent het project. Heb je de engine ergens anders geïnstalleerd, sleep dan de map `UE_5.6` op het batchbestand.
2. Wacht tot de shaders klaar zijn. Het meegeleverde Python-script maakt ontbrekende basismaterialen aan. Je hebt hiervoor geen losse Python-installatie nodig.
3. Kies **Play → Selected Viewport** en klik in het spel. De standaardmap Entry is leeg totdat de game start. Met **D + S** rijd en rol je naar rechts. Met **Spatie** spring je en met **Esc** stop je de sessie.

**Liever bouwen in Visual Studio?** Rechtsklik op Gale.uproject, kies Meer opties weergeven → Generate Visual Studio project files. Open Gale.sln, selecteer Development Editor en Win64 en bouw Gale. Open daarna Gale.uproject.

## Beeld en materialen

De golven en schuimkoppen veranderen met het weer. Het water buigt over de rand van de kliffen en spat onderaan uiteen in schuim en nevel. `Source/Gale/Weather.cpp` regelt het licht, de neerslag en de bliksem. `Tools/Weather.py` bevat de shaders voor het water en het weer. De bestaande M_Solar en M_Tide blijven beschikbaar als reserve. De Blender-afbeeldingen in Preview tonen de eerdere versie. De huidige belichting en oppervlakken zijn zichtbaar tijdens Play in Unreal.

Voor een vaste testlocatie kun je UnrealEditor.exe starten met het absolute pad naar Gale.uproject gevolgd door `-game -windowed -ResX=1600 -ResY=900 -GaleView=790`. Dit plaatst de robot bij de eerste waterval. Voeg bijvoorbeeld `-GaleLevel=2` toe voor de stormbaan. De parameters GaleView en GaleLevel gelden alleen voor editorbuilds. Met P verberg je de HUD voor een foto.

### Modellen en materialen van de kust

De Unreal-assets in `Content/CoastArt` zijn direct speelbaar. De rotsen gebruiken Nanite. Het gras en de varens gebruiken gemaskeerde, dubbelzijdige materialen. Alle onderstaande bronnen vallen onder de [CC0-licentie van Poly Haven](https://polyhaven.com/license).

- [Rock Face 01](https://polyhaven.com/a/rock_face_01), [Rock Moss Set 01](https://polyhaven.com/a/rock_moss_set_01) en [Coast Rocks 03](https://polyhaven.com/a/coast_rocks_03)
- [Fern 02](https://polyhaven.com/a/fern_02) en [Grass Bermuda 01](https://polyhaven.com/a/grass_bermuda_01)
- [Cliff Side](https://polyhaven.com/a/cliff_side) en [Leafy Grass](https://polyhaven.com/a/leafy_grass)
- [Mountainside](https://polyhaven.com/a/mountainside) voor de rotswanden met 8K-texturen
- [Palm Tree Bark](https://polyhaven.com/a/palm_tree_bark) en [Aerial Grass Rock](https://polyhaven.com/a/aerial_grass_rock) voor stammen en eilandhellingen
- [Brown Mud Leaves 01](https://polyhaven.com/a/brown_mud_leaves_01) en [Snow 02](https://polyhaven.com/a/snow_02) voor de herfst- en winterbodem

De palmkronen, stammen en verre bergkammen worden in Studio.h gemodelleerd. De nevel bestaat uit hoogtemist en bewegende transparante lagen achter de baan. De geïmporteerde Nanite-bergwanden staan tussen de groene eilanden en de verre bergkammen. Het eerdere beeld van dezelfde locatie staat in [de vorige preview](Preview/Coast-4K.png).

Voor een nieuwe import gebruikt `Tools/ImportCoast.py` de 4K FBX-bestanden en de losse 4K JPG-kaarten (diff, nor_dx, arm en voor planten alpha) in `Intermediate/CoastArt`. Voor mountainside zijn de FBX en de JPG-kaarten in de 8K-variant nodig. De bestanden in Intermediate zijn alleen nodig voor de import. De Blender-export bevat alleen de procedurele geometrie.

Gebruik in een editorbuild `-game -GaleView=1280 -GalePan` om de camera langs het eerste zwevende platform te laten bewegen. De extra controle in `Tests/Mesh.cpp` telt per platform de driehoeksoppervlakte op landingshoogte om dubbele dekken op te sporen.

## De eerste rit

Probeer eerst **rechts + B** of **D + S**. Je versnelt en rolt onder de gevaren door of verslaat ze. Met B ingedrukt negeer je de blauwe springplaten en volg je de lage route. Laat de stick naar rechts staan terwijl de turbo je door de looping stuurt. De camera blijft rechtop. Probeer daarna B vóór de eerste blauwe springplaat los te laten. Volg de ringen over de hoger gelegen platforms met A.

| Actie | Xbox One | Toetsenbord |
|---|---|---|
| Rijden of tegensturen | Stick of D-pad links/rechts | A/D of pijlen |
| Springaanval, langer vasthouden voor hoogte | A | Spatie |
| Rollen bij snelheid, springplaat overslaan | B of omlaag | S of pijl omlaag |
| Opladen bij stilstand | Houd B vast, tik A herhaaldelijk, laat B los | Houd S vast, tik spatie, laat S los |
| Opnieuw beginnen | Menu | R |
| Fotostand, wereld stil en HUD uit | View | P |
| Volgende baan of direct kiezen | RB | 1, 2, 3 of 4 |
| Bliksem aan of uit | — | F |
| Interne resolutie 75% of 100% | LB | Q |
| Eigen baan laden of herladen | — | L |

De eerste baan **Sunbreak Coast** heeft drie loopings, 13 platforms, negen drones en zeven watervallen. De finish staat 473,6 meter naar rechts. **Tideglass Run** is 186,8 meter breed en heeft twee loopings. De genoemde afstanden zijn horizontaal. Het werkelijk afgelegde traject hangt af van je route.

De eerste volledige ronde door elke looping geeft 500 punten. Drones zijn 100, 200, 400 en maximaal 800 punten waard binnen één luchtreeks. De finish telt 100 per overgehouden ring en maximaal 6000 tijdpunten, met 50 minder per verstreken hele seconde. Iedere volgende grens van 100 ringen geeft een leven. Een treffer kost alle ringen, waarvan er maximaal 24 terugstuiteren. Zonder ringen kost een treffer een leven. Na het checkpoint start je daar opnieuw, bij nul levens begint een nieuwe rit.

## Een eigen baan maken

1. Open **Baaneditor.html** rechtstreeks in een recente desktopversie van Edge of Chrome. De editor werkt lokaal en hoeft niet geïnstalleerd te worden.
2. Kies een voorbeeld, open een .gale-bestand of kies Nieuwe baan. Sleep de achtergrond, zoom met het wiel en klik in het overzicht om te navigeren. Klik op een gereedschap en plaats een object. Sleep het daarna of vul de getallen rechts in.
3. De schaal is 4 cm per eenheid. Houd voldoende vlakke grond onder een looping. Voor een eerste proef kun je op Nieuwe baan een looping met straal 130 op X 1900 en een turbo op X 1610 plaatsen. De ringen volgen de ondergrond, loopings en platforms automatisch.
4. Kies **Opslaan als…**. Bewaar eigen ontwerpen ook onder een eigen naam buiten Saved. Sla de speelkopie op als `Saved/Courses/Custom.gale` in dit project. Bij een gewone download verplaats je het bestand daarheen. Maak de map zo nodig aan. Kopieer voor een eerste test [NewCoast.gale](Examples/NewCoast.gale) naar die locatie onder de naam `Custom.gale`. Git negeert de lokale map `Saved`.
5. Klik in de actieve game en druk op **L**. Een geldige baan wordt meteen opnieuw gestart. Bij een leesfout blijft de vorige baan actief en verschijnt een melding. Je kunt tussen wijzigingen blijven spelen zonder C++ te compileren. In een verpakte Windows-game geldt de Saved-map van die game.

De editor controleert de structuur en enkele geometrische grenzen. Hij kan niet garanderen dat elke zelfgebouwde sprong haalbaar is. De meegeleverde banen staan in `Content/Courses`. De voorbeelden in de HTML zijn ingebedde kopieën. Open een aangepast bestand expliciet om de laatste wijzigingen te zien.

## Beeld op de RTX 5090

- De configuratie kiest DirectX 12, Shader Model 6, Lumen met hardware raytracing voor verlichting en reflecties, Virtual Shadow Maps en TSR. Controleer onder **Edit → Project Settings → Rendering** of Support Hardware Ray Tracing, Support Compute Skin Cache, Use Hardware Ray Tracing when available en Path Tracing aan staan. Herstart de editor na wijzigingen.
- Voor een eerlijke snelheidstest gebruik je **Standalone Game** of een Development-build op 3840 × 2160. Open de console en gebruik afzonderlijk `stat unit`, `stat gpu` en eventueel `stat scenerendering`. Test dezelfde lage route eerst op 100% en daarna op 75%. Bij 4K komt 75% overeen met 2880 × 1620 vóór opschalen. De editor kan de schermresolutie zelf overschrijven. In Shipping kunnen consolecommando's beperkt zijn.
- Voor foto's kies je Play → Selected Viewport en druk je op **P**. Gebruik Shift+F1 om de muis vrij te geven en kies in de viewport **Lit → Path Tracing**. Is het menu verborgen, gebruik dan F8 om de editorcamera over te nemen. Houd de camera stil totdat de ruis afneemt. Ga terug naar Lit en eventueel met F8 naar de speler, klik in het spel en druk nogmaals op P. De game gebruikt Lumen tijdens het rijden.
- De kust is verdeeld in secties van 20,48 m. Alleen ringen in de omgeving van de speler krijgen een plek in de herbruikbare verzameling modellen. De deeltjes gebruiken drie groepen met elk maximaal 128 instanties. De simulatie draait op 60 vaste stappen per seconde. De presentatie interpoleert tussen opeenvolgende posities.

## Problemen oplossen

- **Geen compileerresultaat** — Kijk naar de eerste fout in het venster van Start-Gale.bat. De compilerlog staat doorgaans in `%LOCALAPPDATA%\UnrealBuildTool\Log.txt`. Controleer de engineversie en de Windows SDK.
- **Grijze vormen, ontbrekende kleur of water** — Controleer Window → Output Log op LogPython of ShaderCompileWorker. Controleer onder Plugins of Python Editor Script Plugin, Editor Scripting Utilities en Procedural Mesh Component actief zijn. Na herstel kun je via Tools → Execute Python Script het bestand `Content/Python/init_unreal.py` opnieuw uitvoeren. Het slaat bestaande materialen over. Hernoem een onvolledig materiaal eerst als je het wilt bewaren.
- **Geen invoer** — Klik in de viewport en controleer met Windows + R → joy.cpl of de controller via USB of Bluetooth reageert. Probeer D en spatie. Gebruik geen Simulate.
- **Windows-build maken** — Start eerst één keer de editor en controleer de materialen. Kies Platforms → Windows → Package Project. Test eerst een Development-build. De vier ingebouwde baanbestanden moeten worden meegeleverd via de instelling DirectoriesToAlwaysStageAsUFS.
- **Eigen baan weg** — De Saved-map kan bij het opschonen van een Unreal-project verdwijnen. Bewaar je originele bestanden buiten deze map.

## Code en verificatie

- `Source/Gale/Sunbreak.h` leest de baanbestanden en berekent de ondergrond en de ringverdeling.
- `Source/Gale/Run.h` verwerkt beweging, zwaartekracht, sprongbuffer, eenrichtingsplatforms, loopings, score en treffers. Het model gebruikt een baansnelheid met een teken voor de rijrichting. Ondersteboven is voldoende snelheid nodig om contact te houden. Je kunt van een wand of plafond springen. Buiten de voorgedefinieerde loopings kun je niet willekeurig over muren rijden.
- `Source/Gale/Studio.h` genereert de modellen uit driehoeken. Het bestand definieert ook kleur, ruwheid, metaalgehalte en lichtuitstraling per oppervlak. `GaleMode.cpp` verzorgt de Unreal-integratie, camera, verlichting, invoer, effecten en HUD.
- Open een **x64 Native Tools Command Prompt for VS 2022** in de projectmap en voer `Test-Gale.bat` uit voor de losse tests. Met Node.js 20 of nieuwer draait de editortest mee. Het testscript raakt je eigen baan niet aan.
- De Blender-voorbeelden zijn reproduceerbaar met de optionele hulpmiddelen in Tools. Bouw vanuit de projectmap `cl /std:c++20 /EHsc /O2 Tools\Export.cpp`. Voer `Export.exe` uit voor de lus of `Export.exe 160` voor de close-up. Render respectievelijk met `blender -b -P Tools/Preview.py -- loop 1440` of `blender -b -P Tools/Preview.py -- ride 1120`. De export overschrijft Coast.obj en Coast.mtl in de huidige map. Blender is niet vereist om te spelen.

De losse tests controleren onder meer de geometrie, de zwevende platforms, de spelregels en de routes door alle vier de banen. De Blender-export bevat alleen de procedurele onderdelen. De schermafbeelding bovenaan komt uit de speelbare Unreal-versie.

[Visual Studio voor Unreal](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine?application_version=5.6) · [Path Tracer](https://dev.epicgames.com/documentation/en-us/unreal-engine/path-tracer-in-unreal-engine?application_version=5.6)
