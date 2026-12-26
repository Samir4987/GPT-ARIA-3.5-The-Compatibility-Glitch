#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <propidl.h>
#include <gdiplus.h>
#include <mmsystem.h>
#include <string>
#include <vector>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

// GPT x ARIA 3.5: The Compatibility Glitch - Milestone 5 (Rule 69 controls)
// Native Win32/GDI+ renderer with external transparent PNG character sprites.
using namespace Gdiplus;
static ULONG_PTR gdiplusToken=0;
static Bitmap* characterSprites[5][4]{};
static std::string assetRoot;
static int lastMoveFrame=-100;
static const int W=960,H=600, GRID_X=150, GRID_Y=95, TILE_W=132, TILE_H=94;
static HWND g_hwnd=nullptr; static HFONT fBig=nullptr,fMed=nullptr,fSmall=nullptr;
static int scene=0, px=2,py=2,room=0,compatibility=0,ending=0,fragments=0,frame=0,questStage=0,anchors=0;
static bool showHelp=false,showInventory=false,showQuest=false,musicOn=true;
static std::string statusLine="G - Start new game";
static bool collected[3]={false,false,false}, anchorOn[3]={false,false,false};
static std::vector<char> musicData;
struct Line{std::string speaker,text;}; static std::vector<Line> dialogue; static size_t lineIndex=0;
static COLORREF C(int r,int g,int b){return RGB(r,g,b);} 
static void Fill(HDC d,int x,int y,int w,int h,COLORREF c){HBRUSH b=CreateSolidBrush(c);RECT r{x,y,x+w,y+h};FillRect(d,&r,b);DeleteObject(b);} 
static void Border(HDC d,int x,int y,int w,int h,COLORREF c,int t=2){HPEN p=CreatePen(PS_SOLID,t,c);HPEN op=(HPEN)SelectObject(d,p);HBRUSH ob=(HBRUSH)SelectObject(d,GetStockObject(NULL_BRUSH));Rectangle(d,x,y,x+w,y+h);SelectObject(d,ob);SelectObject(d,op);DeleteObject(p);} 
static void Txt(HDC d,int x,int y,const std::string&s,COLORREF c=RGB(235,241,255),HFONT f=nullptr){SetBkMode(d,TRANSPARENT);SetTextColor(d,c);HFONT old=(HFONT)SelectObject(d,f?f:fMed);TextOutA(d,x,y,s.c_str(),(int)s.size());SelectObject(d,old);} 
static void Center(HDC d,int y,const std::string&s,COLORREF c=RGB(235,241,255),HFONT f=nullptr){SIZE z{};HFONT old=(HFONT)SelectObject(d,f?f:fMed);GetTextExtentPoint32A(d,s.c_str(),(int)s.size(),&z);SelectObject(d,old);Txt(d,(W-z.cx)/2,y,s,c,f);} 
static void Panel(HDC d,int x,int y,int w,int h){Fill(d,x,y,w,h,C(9,16,36));Fill(d,x+3,y+3,w-6,h-6,C(20,31,59));Border(d,x,y,w,h,C(83,125,205),3);} 
static void Sfx(bool good=true){MessageBeep(good?MB_OK:MB_ICONWARNING);} 
static void MakeMusic(){
    const int rate=11025, seconds=8, samples=rate*seconds; musicData.assign(44+samples,0);
    auto put32=[&](int p,uint32_t v){for(int i=0;i<4;i++)musicData[p+i]=(char)((v>>(8*i))&255);};
    auto put16=[&](int p,uint16_t v){musicData[p]=(char)(v&255);musicData[p+1]=(char)(v>>8);};
    memcpy(&musicData[0],"RIFF",4);put32(4,36+samples);memcpy(&musicData[8],"WAVEfmt ",8);put32(16,16);put16(20,1);put16(22,1);put32(24,rate);put32(28,rate);put16(32,1);put16(34,8);memcpy(&musicData[36],"data",4);put32(40,samples);
    const double notes[]={261.63,329.63,392.00,329.63,293.66,349.23,440.00,392.00};
    for(int i=0;i<samples;i++){double t=(double)i/rate;int n=(int)(t*2.0)%8;double local=fmod(t,0.5);double env=std::min(1.0,local*16.0)*std::max(0.0,1.0-local*2.0);double wave=sin(6.28318530718*notes[n]*t);musicData[44+i]=(char)(128+(int)(wave*env*18.0));}
}
static void Music(){if(musicOn){if(musicData.empty())MakeMusic();PlaySoundA(musicData.data(),nullptr,SND_MEMORY|SND_ASYNC|SND_LOOP);}else PlaySoundA(nullptr,nullptr,0);}
static void Save(){if(scene==0||scene==1)return;std::ofstream o("compatibility_save.dat");if(o){o<<3<<' '<<scene<<' '<<px<<' '<<py<<' '<<room<<' '<<compatibility<<' '<<ending<<' '<<fragments<<' '<<questStage<<' '<<anchors;for(bool b:collected)o<<' '<<(b?1:0);for(bool b:anchorOn)o<<' '<<(b?1:0);}}
static void Load(){std::ifstream i("compatibility_save.dat");int ver=0,s=0,x=2,y=2,r=0,c=0,e=0,n=0,q=0,aN=0,a=0,b=0,d=0,u=0,v=0,w=0;if(i&&i>>ver>>s>>x>>y>>r>>c>>e>>n>>q>>aN>>a>>b>>d>>u>>v>>w&&ver==3){scene=std::clamp(s,0,4);px=std::clamp(x,0,4);py=std::clamp(y,0,3);room=std::clamp(r,0,2);compatibility=c;ending=e;fragments=std::clamp(n,0,3);questStage=std::clamp(q,0,3);anchors=std::clamp(aN,0,3);collected[0]=a!=0;collected[1]=b!=0;collected[2]=d!=0;anchorOn[0]=u!=0;anchorOn[1]=v!=0;anchorOn[2]=w!=0;statusLine="Save loaded. Welcome back.";Sfx();}else{scene=0;statusLine="No compatible save found. Press G to start a new game.";Sfx(false);}InvalidateRect(g_hwnd,nullptr,FALSE);}
static void StartDialogue(std::vector<Line> v){dialogue=std::move(v);lineIndex=0;scene=1;}
static void EndDialogue(){scene=2;statusLine="Explore, speak to the archive crew and complete your quest.";Save();}
static void NextLine(){if(lineIndex+1<dialogue.size())++lineIndex;else EndDialogue();Sfx();}
static void Begin(){room=0;px=2;py=2;compatibility=0;ending=0;fragments=0;questStage=0;anchors=0;for(bool &b:collected)b=false;for(bool &b:anchorOn)b=false;StartDialogue({{"GPT","The Digital Archive is still unstable. Three memory fragments are missing."},{"ARIA 3.5","And the coffee machine still has administrator privileges."},{"GPT","It has been useful during emergencies."},{"ARIA 3.5","It made a latte during a fire drill."},{"GPT","A remarkably calm response."},{"ARIA 3.5","Let's find the fragments. Try not to promote any appliances."}});Music();}
static const char* roomName(){return room==0?"CENTRAL ARCHIVE":room==1?"MEMORY GALLERY":"GLITCH GARDEN";}
// Character IDs: 0 GPT, 1 ARIA 3.5, 2 Archive Keeper, 3 Gallery Curator, 4 Garden Guide.
// Pose IDs: 0 idle, 1 walk A, 2 walk B, 3 interaction gesture.
static void LoadCharacterSprites(){
    const char* names[5]={"GPT","ARIA_3_5","Archive_Keeper","Gallery_Curator","Garden_Guide"};
    const char* poses[4]={"idle","walk_a","walk_b","gesture"};
    char exe[MAX_PATH]{}; GetModuleFileNameA(nullptr,exe,MAX_PATH);
    std::string base(exe); size_t slash=base.find_last_of("\\/"); if(slash!=std::string::npos)base.resize(slash+1); else base="";
    assetRoot=base+"assets\\characters\\";
    for(int c=0;c<5;c++)for(int pose=0;pose<4;pose++){
        std::string path=assetRoot+names[c]+"_"+poses[pose]+".png";
        Bitmap* bmp=Bitmap::FromFile(std::wstring(path.begin(),path.end()).c_str(),FALSE);
        if(bmp && bmp->GetLastStatus()==Ok)characterSprites[c][pose]=bmp; else {delete bmp;characterSprites[c][pose]=nullptr;}
    }
}
static void DrawCharacter(HDC d,int x,int y,int who,int pose=0,int size=76){
    if(who<0||who>=5)return;
    if(who==0 && pose==0 && frame-lastMoveFrame<5)pose=1+((frame/2)%2);
    Bitmap* bmp=characterSprites[who][pose];
    if(!bmp)bmp=characterSprites[who][0];
    if(!bmp)return;
    Graphics g(d); g.SetCompositingMode(CompositingModeSourceOver); g.SetInterpolationMode(InterpolationModeNearestNeighbor); g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.DrawImage(bmp,Rect(x,y,size,size),0,0,(INT)bmp->GetWidth(),(INT)bmp->GetHeight(),UnitPixel);
}
static void FreeCharacterSprites(){for(int c=0;c<5;c++)for(int p=0;p<4;p++){delete characterSprites[c][p];characterSprites[c][p]=nullptr;}}
static void DrawCrystal(HDC d,int x,int y,int idx){COLORREF col=idx==0?C(95,225,255):idx==1?C(190,140,255):C(255,205,105);POINT p[6]={{x+18,y},{x+34,y+10},{x+34,y+27},{x+18,y+38},{x+2,y+27},{x+2,y+10}};HBRUSH b=CreateSolidBrush(col);HPEN pen=CreatePen(PS_SOLID,2,C(235,245,255));HBRUSH ob=(HBRUSH)SelectObject(d,b);HPEN op=(HPEN)SelectObject(d,pen);Polygon(d,p,6);SelectObject(d,ob);SelectObject(d,op);DeleteObject(b);DeleteObject(pen);}
static void DrawMap(HDC d){Fill(d,0,0,W,H,C(7,12,29));for(int y=0;y<4;y++)for(int x=0;x<5;x++){int xx=GRID_X+x*TILE_W,yy=GRID_Y+y*TILE_H;COLORREF tile=((x+y+room)%2)?C(25,39,70):C(19,31,58);Fill(d,xx,yy,TILE_W-4,TILE_H-4,tile);Border(d,xx,yy,TILE_W-4,TILE_H-4,C(43,65,105),1);}
    // Decorative room-specific architecture
    if(room==0){Fill(d,GRID_X+2*TILE_W+38,GRID_Y+TILE_H+16,48,52,C(32,122,178));Border(d,GRID_X+2*TILE_W+38,GRID_Y+TILE_H+16,48,52,C(126,226,255),3);Fill(d,GRID_X+2*TILE_W+43,GRID_Y+2*TILE_H+12,40,52,C(100,75,160));Border(d,GRID_X+2*TILE_W+43,GRID_Y+2*TILE_H+12,40,52,C(190,155,255),3);}
    if(room==1){for(int i=0;i<3;i++){Fill(d,GRID_X+(i+1)*TILE_W+35,GRID_Y+TILE_H+10,55,65,C(45,57,103));Border(d,GRID_X+(i+1)*TILE_W+35,GRID_Y+TILE_H+10,55,65,C(125,160,230),2);}}
    if(room==2){for(int i=0;i<5;i++){Fill(d,GRID_X+i*TILE_W+20,GRID_Y+3*TILE_H+15,14,25,C(35,115,85));Fill(d,GRID_X+i*TILE_W+15,GRID_Y+3*TILE_H+10,24,12,C(50,150,105));}}
    // portals
    Fill(d,GRID_X+8,GRID_Y+2*TILE_H+16,28,48,C(40,105,155));Border(d,GRID_X+8,GRID_Y+2*TILE_H+16,28,48,C(120,220,255),2);Fill(d,GRID_X+4*TILE_W+94,GRID_Y+2*TILE_H+16,28,48,C(40,105,155));Border(d,GRID_X+4*TILE_W+94,GRID_Y+2*TILE_H+16,28,48,C(120,220,255),2);
    // NPCs and quest markers
    if(room==0)DrawCharacter(d,GRID_X+TILE_W+25,GRID_Y+TILE_H-2,2);
    if(room==1)DrawCharacter(d,GRID_X+3*TILE_W+25,GRID_Y+2*TILE_H-2,3);
    if(room==2)DrawCharacter(d,GRID_X+2*TILE_W+25,GRID_Y+TILE_H-2,4);
    int fx=room==0?0:room==1?4:0,fy=room==0?0:room==1?0:3;if(!collected[room])DrawCrystal(d,GRID_X+fx*TILE_W+45,GRID_Y+fy*TILE_H+25,room);
    // anchor nodes are a secondary quest after collecting fragments
    if(questStage>=2&&!anchorOn[room]){int ax=room==0?4:room==1?0:4,ay=room==0?0:room==1?3:0;Fill(d,GRID_X+ax*TILE_W+48,GRID_Y+ay*TILE_H+28,30,30,C(45,135,125));Border(d,GRID_X+ax*TILE_W+48,GRID_Y+ay*TILE_H+28,30,30,C(145,255,210),3);}
    DrawCharacter(d,GRID_X+px*TILE_W+28,GRID_Y+py*TILE_H-2,0,0,78);
    Panel(d,20,15,920,62);Txt(d,40,30,std::string(roomName())+"  |  WASD MOVE  E INTERACT  L QUEST  I ITEMS  H CONTROLS",C(190,218,255),fSmall);Txt(d,760,51,"FRAGMENTS "+std::to_string(fragments)+"/3",C(255,220,135),fSmall);
    Panel(d,20,490,920,85);Txt(d,40,507,statusLine,C(255,224,150),fMed);Txt(d,40,538,"Find the archive crew. Glowing crystals and marked nodes advance your quest.",C(170,190,220),fSmall);
}
static void DrawDialogue(HDC d){DrawMap(d);Fill(d,0,0,W,H,C(5,9,22));int speaker=dialogue[lineIndex].speaker=="ARIA 3.5"?1:0;DrawCharacter(d,205,250,speaker,3,142);DrawCharacter(d,690,250,1-speaker,0,142);Panel(d,55,420,850,145);Txt(d,82,440,dialogue[lineIndex].speaker,C(130,215,255),fMed);Txt(d,82,477,dialogue[lineIndex].text,C(240,243,255),fMed);Txt(d,82,530,"J: Previous line     K: Continue",C(255,218,135),fSmall);}
static void DrawQuest(HDC d){Panel(d,205,130,550,360);Center(d,155,"QUEST JOURNAL",C(130,215,255),fBig);Txt(d,250,225,"MAIN QUEST: REPAIR THE ARCHIVE",C(255,220,135),fMed);Txt(d,250,270,questStage==0?"[ ] Speak to the Archive Keeper": "[x] Speak to the Archive Keeper",C(235,240,255),fSmall);Txt(d,250,305,fragments==3?"[x] Recover all three memory fragments":"[ ] Recover memory fragments ("+std::to_string(fragments)+"/3)",C(235,240,255),fSmall);Txt(d,250,340,anchors==3?"[x] Reactivate all three archive anchors":"[ ] Reactivate anchors ("+std::to_string(anchors)+"/3)",C(235,240,255),fSmall);Txt(d,250,385,questStage>=3?"[x] Restore the Archive Core":"[ ] Restore the Archive Core",C(235,240,255),fSmall);Center(d,445,"L - Close journal",C(255,220,135),fSmall);}
static void DrawOverlay(HDC d){
    if(showInventory){
        Panel(d,265,150,430,300);Center(d,180,"INVENTORY",C(130,215,255),fBig);
        Txt(d,315,245,"Memory fragments: "+std::to_string(fragments)+" / 3",C(245,240,255),fMed);
        for(int i=0;i<3;i++){DrawCrystal(d,320+i*90,290,i);Txt(d,312+i*90,340,collected[i]?"FOUND":"MISSING",collected[i]?C(130,235,175):C(170,180,205),fSmall);}
        Center(d,405,"I - Close",C(255,220,135),fSmall);
    }
    if(showHelp){
        Panel(d,155,95,650,420);Center(d,120,"RULE 69 - APPROVED CONTROLS",C(130,215,255),fBig);
        Txt(d,220,185,"W / A / S / D - Move",C(235,240,255),fMed);
        Txt(d,220,220,"E - Interact with characters, portals and items",C(235,240,255),fMed);
        Txt(d,220,255,"I - Inventory       L - Quest journal",C(235,240,255),fMed);
        Txt(d,220,290,"H - Controls       M - Music",C(235,240,255),fMed);
        Txt(d,220,335,"Dialogue: J - Previous line    K - Continue",C(235,240,255),fMed);
        Txt(d,220,375,"Puzzle: J - Safe choice    K - Risky choice",C(235,240,255),fMed);
        Txt(d,220,415,"B - Back from puzzle    G - Start / return to title",C(255,220,135),fSmall);
        Center(d,470,"F - Load save from the title screen",C(190,205,230),fSmall);
        Center(d,490,"Press H again to close these controls",C(255,220,135),fSmall);
    }
}
static void DrawTitle(HDC d){
    Fill(d,0,0,W,H,C(6,10,26));
    for(int i=0;i<70;i++){int x=(i*137+41)%W,y=(i*71+19)%H;Fill(d,x,y,2+(i%2),2+(i%2),C(45+(i%4)*18,75,135));}
    Panel(d,85,75,790,420);Center(d,125,"GPT  x  ARIA 3.5",C(120,215,255),fBig);
    Center(d,185,"THE COMPATIBILITY GLITCH",C(245,245,255),fBig);
    Center(d,245,"MILESTONE 5 - RULE 69 CONTROLS",C(180,205,235),fMed);
    Center(d,330,"G - New game",C(255,220,135),fMed);
    Center(d,370,"F - Load save     H - Controls     M - Music",C(190,205,230),fSmall);
    Center(d,465,"Offline native C++ / Win32  |  32-bit target",C(105,135,180),fSmall);
}
static void DrawPuzzle(HDC d){
    Fill(d,0,0,W,H,C(8,13,30));Center(d,65,"ARCHIVE CORE RESTORATION",C(125,215,255),fBig);
    Center(d,130,"Choose a careful recovery sequence",C(205,215,235),fMed);Panel(d,150,180,660,290);
    Txt(d,195,210,"Verify the source before changing data",C(235,240,255),fMed);
    Txt(d,195,260,"Restore a backup, then test the result",C(235,240,255),fMed);
    Txt(d,195,310,"Check stability and confirm the repair",C(235,240,255),fMed);
    Txt(d,195,380,"J - Apply the safe restoration choice",C(255,220,135),fMed);
    Txt(d,195,415,"K - Rush the repair and risk a glitch",C(180,190,215),fSmall);
    Txt(d,195,448,"B - Return to the archive map",C(180,190,215),fSmall);
    Txt(d,150,500,"Safe steps: "+std::to_string(compatibility)+" points",C(125,215,255),fMed);
    Txt(d,150,530,statusLine,C(255,225,155),fSmall);
}
static void DrawEnding(HDC d){
    Fill(d,0,0,W,H,C(8,13,30));Center(d,95,"ARCHIVE STATUS: STABLE",C(125,220,255),fBig);
    if(ending==1){Center(d,200,"ENDING 1: A WELL-DESIGNED TEAM",C(255,225,145),fBig);Center(d,280,"GPT, ARIA and the archive crew restored every system.",C(230,235,250),fMed);Center(d,325,"ARIA still wants to revoke the coffee machine's admin access.",C(190,205,230),fMed);}
    else{Center(d,200,"ENDING 2: MOSTLY FUNCTIONAL",C(255,190,130),fBig);Center(d,280,"The archive works, though a few glitches remain.",C(230,235,250),fMed);Center(d,325,"The crew has prepared a very long improvement list.",C(190,205,230),fMed);}
    Center(d,420,"G - Return to title",C(255,220,135),fMed);
}
static void Interact(){int fx=room==0?0:room==1?4:0,fy=room==0?0:room==1?0:3;if(px==fx&&py==fy&&!collected[room]){collected[room]=true;++fragments;if(fragments==3)questStage=2;statusLine="Memory fragment recovered! Quest updated.";Sfx();Save();return;}
    // NPC positions
    if(room==0&&px==1&&py==1){questStage=std::max(questStage,1);StartDialogue({{"ARCHIVE KEEPER","The archive is failing. I can guide you, but the fragments are scattered."},{"GPT","We will recover them and restore the Core."},{"ARIA 3.5","First, let's avoid touching anything labelled 'experimental'."},{"ARCHIVE KEEPER","When the fragments are found, reactivate the three anchors."}});return;}
    if(room==1&&px==3&&py==2){StartDialogue({{"GALLERY CURATOR","Every fragment stores a memory of how this archive was built."},{"ARIA 3.5","A reminder that good systems need good documentation."},{"GPT","I have documented the coffee machine."},{"GALLERY CURATOR","That is not what I meant."}});return;}
    if(room==2&&px==2&&py==1){StartDialogue({{"GARDEN GUIDE","The anchors are tangled in the Glitch Garden."},{"GPT","We can reactivate them once all fragments are recovered."},{"ARIA 3.5","And maybe plant something that isn't a corrupted spreadsheet."}});return;}
    if(questStage>=2){int ax=room==0?4:room==1?0:4,ay=room==0?0:room==1?3:0;if(px==ax&&py==ay&&!anchorOn[room]){anchorOn[room]=true;++anchors;statusLine="Archive anchor reactivated ("+std::to_string(anchors)+"/3).";Sfx();Save();return;}}
    if(room==0&&px==4&&py==3){if(anchors<3){statusLine="The Core needs all three anchors reactivated.";Sfx(false);return;}scene=3;statusLine="Choose a restoration sequence.";return;}
    if(px==0&&py==2){room=(room+2)%3;px=4;py=2;statusLine=std::string("Entered ")+roomName()+".";Sfx();Save();return;}if(px==4&&py==2){room=(room+1)%3;px=0;py=2;statusLine=std::string("Entered ")+roomName()+".";Sfx();Save();return;}
    statusLine="Nothing to interact with here. Check the quest journal (L).";Sfx(false);
}
static void Choose(int n){if(n==1){compatibility+=1;statusLine="Safe step completed. The archive signal is stabilizing.";Sfx();}else{compatibility-=1;statusLine="A rushed repair caused a feedback loop.";Sfx(false);}if(compatibility>=3||compatibility<=-2){ending=compatibility>=3?1:2;questStage=3;scene=4;Save();}}
static void Paint(){PAINTSTRUCT ps;HDC d=BeginPaint(g_hwnd,&ps);if(!fBig){fBig=CreateFontA(32,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,ANSI_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,"Arial");fMed=CreateFontA(20,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,ANSI_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,"Arial");fSmall=CreateFontA(15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,ANSI_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,"Arial");}switch(scene){case 0:DrawTitle(d);break;case 1:DrawDialogue(d);break;case 2:DrawMap(d);break;case 3:DrawPuzzle(d);break;case 4:DrawEnding(d);break;}if(showHelp||showInventory||showQuest){if(showQuest)DrawQuest(d);else DrawOverlay(d);}EndPaint(g_hwnd,&ps);}
static bool IsRule69Key(WPARAM k){
    switch(k){
        case 'W':case 'E':case 'I':case 'A':case 'S':case 'D':case 'F':case 'G':
        case 'H':case 'J':case 'K':case 'L':case 'Z':case 'X':case 'C':case 'V':
        case 'B':case 'M': return true;
        default: return false;
    }
}
static void KeyDown(WPARAM k){
    // Rule 69: ignore every key outside the approved WEIASDFGHJKLZXCVBM set.
    if(!IsRule69Key(k))return;

    if(k=='M'){
        musicOn=!musicOn;Music();
        statusLine=musicOn?"Ambient music enabled.":"Ambient music muted.";
        InvalidateRect(g_hwnd,nullptr,FALSE);return;
    }

    // Panels are toggled closed with the same approved key that opened them.
    if(showHelp||showInventory||showQuest){
        if((showHelp&&k=='H')||(showInventory&&k=='I')||(showQuest&&k=='L'))
            showHelp=showInventory=showQuest=false;
        InvalidateRect(g_hwnd,nullptr,FALSE);return;
    }

    if(k=='H'){
        showHelp=true;InvalidateRect(g_hwnd,nullptr,FALSE);return;
    }
    if(k=='I'&&scene==2){
        showInventory=true;InvalidateRect(g_hwnd,nullptr,FALSE);return;
    }
    if(k=='L'&&scene==2){
        showQuest=true;InvalidateRect(g_hwnd,nullptr,FALSE);return;
    }

    if(scene==0){
        if(k=='G')Begin();
        else if(k=='F')Load();
    }else if(scene==1){
        if(k=='K')NextLine();
        else if(k=='J'&&lineIndex>0){--lineIndex;Sfx();}
    }else if(scene==2){
        int nx=px,ny=py;
        if(k=='A')nx--;
        if(k=='D')nx++;
        if(k=='W')ny--;
        if(k=='S')ny++;
        if(nx>=0&&nx<5&&ny>=0&&ny<4){
            if(nx!=px||ny!=py)lastMoveFrame=frame;
            px=nx;py=ny;
        }
        if(k=='E')Interact();
        Save();
    }else if(scene==3){
        if(k=='J')Choose(1);
        else if(k=='K')Choose(2);
        else if(k=='B'){scene=2;statusLine="Returned to the archive map.";}
    }else if(scene==4&&k=='G'){
        scene=0;statusLine="G - Start new game";
    }
    InvalidateRect(g_hwnd,nullptr,FALSE);
}
static LRESULT CALLBACK WndProc(HWND h,UINT m,WPARAM w,LPARAM l){switch(m){case WM_PAINT:Paint();return 0;case WM_KEYDOWN:KeyDown(w);return 0;case WM_TIMER:++frame;if(scene==2||scene==1)InvalidateRect(h,nullptr,FALSE);return 0;case WM_DESTROY:Save();PlaySoundA(nullptr,nullptr,0);KillTimer(h,1);PostQuitMessage(0);return 0;case WM_ERASEBKGND:return 1;}return DefWindowProcA(h,m,w,l);}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE,LPSTR,int show){GdiplusStartupInput gdiplusInput; if(GdiplusStartup(&gdiplusToken,&gdiplusInput,nullptr)!=Ok)return 1; LoadCharacterSprites(); WNDCLASSA wc{};wc.lpfnWndProc=WndProc;wc.hInstance=inst;wc.lpszClassName="GPTAriaGlitchWindow";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);RegisterClassA(&wc);RECT r{0,0,W,H};AdjustWindowRect(&r,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,FALSE);g_hwnd=CreateWindowA(wc.lpszClassName,"GPT x ARIA 3.5 - The Compatibility Glitch (Milestone 5 - Rule 69)",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,inst,nullptr);if(!g_hwnd){FreeCharacterSprites();GdiplusShutdown(gdiplusToken);return 1;}SetTimer(g_hwnd,1,120,nullptr);ShowWindow(g_hwnd,show);UpdateWindow(g_hwnd);MSG msg;while(GetMessageA(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageA(&msg);}if(fBig)DeleteObject(fBig);if(fMed)DeleteObject(fMed);if(fSmall)DeleteObject(fSmall);FreeCharacterSprites();GdiplusShutdown(gdiplusToken);return (int)msg.wParam;}
