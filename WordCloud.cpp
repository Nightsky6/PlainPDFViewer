// WordCloud.cpp  -  PDF 기반 워드 클라우드 (WordFreqDialog 동일 테마)
#define NOMINMAX
#include "WordCloud.h"
#include "Lang.h"
#include "Strings.h"
#include "CleanPopup.h"
#include "fpdf_text.h"
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <commctrl.h>
#include <commdlg.h>
#include <gdiplus.h>
#pragma comment(lib,"gdiplus.lib")
#pragma comment(lib,"dwmapi.lib")
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "PopupAnim.h"


// ── 크기 상수 ──────────────────────────────────────────────────
static const int WC_CLOUD_W = 820;
static const int WC_CLOUD_H = 440;
static const int WC_PAD     = 16;
static const int WC_CTL_H   = 24;
static const int WC_BTN_W   = 90;
static const int WC_BTN_H   = 30;
static const int WC_TOP_H   = 54;
static const int WC_BOT_H   = 128;
static const int WC_DLG_W   = WC_CLOUD_W + WC_PAD * 2;
static const int WC_DLG_H   = WC_TOP_H + WC_CLOUD_H + WC_BOT_H;

enum { WCM_SETVAL=WM_USER+101, WCM_GETVAL=WM_USER+102, WCM_SETRANGE=WM_USER+103 };
enum {
    WC_ID_CHK_STOPWORD  = 201,
    WC_ID_COMBO_PALETTE = 202,
    WC_ID_SLIDER_MAXW   = 203,
    WC_ID_SPIN_FROM     = 204,
    WC_ID_SPIN_TO       = 205,
    WC_ID_EDIT_FROM     = 206,
    WC_ID_EDIT_TO       = 207,
    WC_ID_CANVAS        = 210,
    WC_ID_LBL_STAT      = 211,
    WC_ID_CHK_ALLPAGES  = 212,
};

// ── 팔레트 ─────────────────────────────────────────────────────
struct WCPalette { const wchar_t* name; std::vector<DWORD> colors; };
static const WCPalette g_wcPalettes[] = {
    { L"Multi",  { 0xD9344F,0x1A8F6E,0x2F64D6,0xE07B12,0x7348D4,0x0E8FA6,0xC23A8E,0x4C9A2A } },
    { L"Blue",   { 0x0B3A82,0x1557C0,0x2B74E0,0x1B8FC4,0x4A5FD0,0x5C8FE8 } },
    { L"Warm",   { 0xB8231B,0xDB4A1A,0xEE7410,0xD99A0B,0xC2410C,0x9A2E1A } },
    { L"Green",  { 0x0C5A33,0x127F48,0x1C9C5C,0x0E8A84,0x4C9A2A,0x2BAE7A } },
    { L"Purple", { 0x3B2A96,0x5B3FCC,0x7B52E6,0xA046C8,0x5568DE,0x8F63EE } },
};

// ── 불용어 ─────────────────────────────────────────────────────
static const std::set<std::wstring> g_wcStopwords = {
    L"\uc774",L"\uadf8",L"\uc800",L"\uac83",L"\uc218",L"\ub4f1",L"\ubc0f",
    L"\ub97c",L"\uc744",L"\uc758",L"\uac00",L"\uc740",L"\ub294",L"\uc5d0",
    L"\uc5d0\uc11c",L"\ub85c",L"\uc73c\ub85c",L"\uc640",L"\uacfc",L"\ub3c4",
    L"\ub9cc",L"\ud558\ub2e4",L"\uc788\ub2e4",L"\uc5c6\ub2e4",L"\ub418\ub2e4",
    L"\uc54a\ub2e4",L"\uc774\ub2e4",L"\ud558\ub294",L"\uadf8\uac83",
    L"\uc774\uac83",L"\uc800\uac83",L"\ub354",L"\ub610",L"\ub2e4",L"\ud55c",
    L"\uc5b4",L"\uc5b4\uc11c",L"\uc5d0\uac8c",L"\uc758\ud574",L"\ubd80\ud130",
    L"\uae4c\uc9c0",L"\ub77c\uace0",L"\ub77c\ub294",L"\ud558\uace0",
    L"\uc774\uace0",L"\uc778",L"\ub41c",L"\ud560",L"\uc544",L"\uc57c",
    L"\uc5ec",L"\uc774\uc5ec",  // 아래 줄: 자주 쓰는 부사·의존 명사
    L"\uac70\uc758",L"\ud06c\uac8c",L"\ud558\uba74",L"\uac00\uc7a5",L"\ub9e4\uc6b0",L"\ub2e4\uc2dc",L"\ud1b5\ud574",L"\uc704\ud574",L"\ub300\ud55c",L"\ub300\ud574",L"\uacbd\uc6b0",L"\ub54c\ubb38",L"\uadf8\ub9ac\uace0",L"\ud558\uc9c0\ub9cc",L"\uadf8\ub7ec\ub098",L"\ub610\ud55c",L"\ub530\ub77c",L"\ubaa8\ub4e0",L"\uac01\uac01",L"\uc774\ub7f0",L"\uadf8\ub7f0",L"\uc5b4\ub5a4",L"\ub9ce\uc774",L"\ub9ce\uc740",L"\ud568\uaed8",L"\ubc14\ub85c",L"\uc774\ubbf8",L"\uc544\uc9c1",L"\uc57d\uac04",L"\uc870\uae08",L"\uc815\ub3c4",L"\uc6b0\ub9ac",L"\uc5ec\ub7ec",L"\ub4f1\uc758",
    L"the",L"a",L"an",L"is",L"are",L"was",L"were",L"be",L"been",
    L"and",L"or",L"but",L"in",L"on",L"at",L"to",L"of",L"for",
    L"with",L"this",L"that",L"it",L"he",L"she",L"we",L"they",
    L"have",L"has",L"had",L"do",L"does",L"did",L"not",L"as",
    L"from",L"by",L"about",L"i",L"you",L"my",L"your",L"its",
    L"our",L"their",L"all",L"can",L"will",L"would",L"could",
    L"should",L"may",L"might",L"also",L"if",L"then",L"so",
    L"\u306e",L"\u306b",L"\u306f",L"\u3092",L"\u304c",L"\u3067",
    L"\u3068",L"\u3082",L"\u306a",L"\u304b\u3089",L"\u307e\u3067",
    L"\u3088\u308a",L"\u306a\u3069",L"\u3068\u3044\u3046",L"\u3068\u3057\u3066",
    L"\u3042\u308b",L"\u3044\u308b",L"\u3059\u308b",L"\u306a\u308b",
};

static const int WC_SS   = 2;   // 클라우드 비트맵 배율 (화면 확대·저장 시 선명)
static const int WC_CELL = 2;   // 충돌 검사 격자 한 칸 (논리 px)

struct WCWordItem {
    std::wstring   text;
    int            freq;
    int            fontSize;
    DWORD          color;
    Gdiplus::RectF rect;      // 그리는 위치 (MeasureString 상자)
    bool           vertical;  // 90도 회전 여부
    float          bw=0,bh=0; // 가로 상태의 글자 상자 크기
};
struct WCState {
    HWND hDlg=nullptr,hCanvas=nullptr,hChkStop=nullptr,hChkAll=nullptr;
    HWND hCombo=nullptr,hSlider=nullptr,hEditFrom=nullptr,hEditTo=nullptr;
    HWND hSpinFrom=nullptr,hSpinTo=nullptr,hLblStat=nullptr;
    FPDF_DOCUMENT    doc=nullptr;
    int              pageCount=0;
    Gdiplus::Bitmap* pBmp=nullptr;
    std::vector<WCWordItem> words;
    WNDPROC          origCanvas=nullptr;
    ULONG_PTR        gdipToken=0;
    bool*            pDone=nullptr;
    bool hoverGenerate=false,hoverSave=false,hoverClose=false;
};
static WCState* g_wc=nullptr;

static int g_wcW = WC_DLG_W, g_wcH = WC_DLG_H;   // 현재 클라이언트 크기
static RECT WC_GenBtnRect()  { int y=g_wcH-WC_PAD-WC_BTN_H; int x=g_wcW-WC_PAD-WC_BTN_W*2-8; return {x,y,x+WC_BTN_W,y+WC_BTN_H}; }
static RECT WC_SaveBtnRect() { int y=g_wcH-WC_PAD-WC_BTN_H; int x=g_wcW-WC_PAD-WC_BTN_W;    return {x,y,x+WC_BTN_W,y+WC_BTN_H}; }

static void WC_DrawButton(Gdiplus::Graphics& gfx,RECT r,const wchar_t* text,bool hover,bool primary)
{
    // Windows 11 버튼: 강조(파랑) / 기본(흰 바탕 + 옅은 테두리, 아래쪽만 조금 진하게)
    const float x=(float)r.left,y=(float)r.top,w=(float)(r.right-r.left),h=(float)(r.bottom-r.top),rad=4.f;
    auto rr=[&](Gdiplus::GraphicsPath& p,float ax,float ay,float aw,float ah,float ar){
        p.AddArc(ax,ay,ar*2,ar*2,180.f,90.f); p.AddArc(ax+aw-ar*2,ay,ar*2,ar*2,270.f,90.f);
        p.AddArc(ax+aw-ar*2,ay+ah-ar*2,ar*2,ar*2,0.f,90.f); p.AddArc(ax,ay+ah-ar*2,ar*2,ar*2,90.f,90.f);
        p.CloseFigure(); };
    if(primary){
        // 정보창·알림창의 "확인" 버튼과 같은 파랑 그라데이션 + 위쪽 옅은 하이라이트 선
        const float px=x+0.5f,py=y+0.5f,pw=w-1.f,ph=h-1.f;
        Gdiplus::GraphicsPath gp; rr(gp,px,py,pw,ph,rad);
        Gdiplus::Color top=hover?Gdiplus::Color(255,14,148,244):Gdiplus::Color(255,0,137,230);
        Gdiplus::Color bot=hover?Gdiplus::Color(255,0,100,185) :Gdiplus::Color(255,0,108,196);
        Gdiplus::LinearGradientBrush grad(Gdiplus::PointF(px,py),Gdiplus::PointF(px,py+ph),top,bot);
        gfx.FillPath(&grad,&gp);
        Gdiplus::Pen hl(Gdiplus::Color(55,255,255,255),1.f);
        gfx.DrawLine(&hl,px+5.f,py+1.5f,px+pw-5.f,py+1.5f);
        Gdiplus::FontFamily ff(L"Segoe UI");
        Gdiplus::Font font(&ff,9.f,Gdiplus::FontStyleBold,Gdiplus::UnitPoint);
        Gdiplus::SolidBrush tb(Gdiplus::Color(255,255,255,255));
        Gdiplus::StringFormat sf; sf.SetAlignment(Gdiplus::StringAlignmentCenter); sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        gfx.DrawString(text,-1,&font,Gdiplus::RectF(px,py,pw,ph),&sf,&tb);
        return;
    }
    Gdiplus::Color edge,edgeBot,fill;
    fill=hover?Gdiplus::Color(255,0xF6,0xF6,0xF6):Gdiplus::Color(255,0xFF,0xFF,0xFF);
    edge=Gdiplus::Color(255,0xE5,0xE5,0xE5); edgeBot=Gdiplus::Color(255,0xCC,0xCC,0xCC);
    Gdiplus::GraphicsPath o; rr(o,x,y,w,h,rad);
    Gdiplus::SolidBrush b1(edgeBot); gfx.FillPath(&b1,&o);
    Gdiplus::GraphicsPath u; rr(u,x,y,w,h-1.f,rad);
    Gdiplus::SolidBrush b2(edge); gfx.FillPath(&b2,&u);
    Gdiplus::GraphicsPath in; rr(in,x+1.f,y+1.f,w-2.f,h-2.f,rad-1.f);
    Gdiplus::SolidBrush b3(fill); gfx.FillPath(&b3,&in);
    Gdiplus::FontFamily ff(L"Segoe UI");
    Gdiplus::Font font(&ff,9.f,Gdiplus::FontStyleBold,Gdiplus::UnitPoint);
    Gdiplus::SolidBrush tb(primary?Gdiplus::Color(255,255,255,255):Gdiplus::Color(255,0x1A,0x1A,0x1A));
    Gdiplus::StringFormat sf; sf.SetAlignment(Gdiplus::StringAlignmentCenter); sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    gfx.DrawString(text,-1,&font,Gdiplus::RectF(x,y,w,h),&sf,&tb);
}

static void WC_RoundPath(Gdiplus::GraphicsPath& p,float x,float y,float w,float h,float r);
static RECT WC_CloseBtnRect() { return { g_wcW-WC_PAD-30, 10, g_wcW-WC_PAD+2, 10+30 }; }

static void WC_DrawDialog(HWND hWnd)
{
    WCState* s=g_wc;
    PAINTSTRUCT ps; HDC hdc=BeginPaint(hWnd,&ps);
    RECT cr; GetClientRect(hWnd,&cr);
    HDC memDC=CreateCompatibleDC(hdc);
    HBITMAP bm=CreateCompatibleBitmap(hdc,cr.right,cr.bottom);
    HBITMAP old=(HBITMAP)SelectObject(memDC,bm);
    Gdiplus::Graphics gfx(memDC);
    gfx.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    gfx.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
    float W=(float)cr.right,H=(float)cr.bottom;
    Gdiplus::SolidBrush bgBr(Gdiplus::Color(255,255,255,255));
    gfx.FillRectangle(&bgBr,0.f,0.f,W,H);
    Gdiplus::Pen borderPen(Gdiplus::Color(255,218,218,218),1.f);
    gfx.DrawRectangle(&borderPen,0.5f,0.5f,W-1.f,H-1.f);
    Gdiplus::FontFamily ff(L"Segoe UI");
    { Gdiplus::Font font(&ff,11,Gdiplus::FontStyleBold,Gdiplus::UnitPoint);
      Gdiplus::SolidBrush br(Gdiplus::Color(255,20,20,20));
      gfx.DrawString(LS(STR_WC_TITLE),-1,&font,Gdiplus::RectF((float)WC_PAD,14.f,W-(float)WC_PAD*2,28.f),nullptr,&br); }
    { int lineY=g_wcH-WC_PAD-WC_BTN_H-10;
      Gdiplus::Pen sep(Gdiplus::Color(255,230,230,230),1.f);
      gfx.DrawLine(&sep,(float)WC_PAD,(float)lineY,W-(float)WC_PAD,(float)lineY); }
    if(s){ WC_DrawButton(gfx,WC_GenBtnRect(), LS(STR_WC_GENERATE),s->hoverGenerate,true);
           WC_DrawButton(gfx,WC_SaveBtnRect(),LS(STR_WC_SAVE),    s->hoverSave,   false); }
    // 닫기 버튼 (X)
    { RECT cr2=WC_CloseBtnRect();
      float bx=(float)cr2.left,by=(float)cr2.top,bw=(float)(cr2.right-cr2.left),bh=(float)(cr2.bottom-cr2.top);
      bool hc=s&&s->hoverClose;
      if(hc){ Gdiplus::GraphicsPath hp; WC_RoundPath(hp,bx,by,bw,bh,4.f);
              Gdiplus::SolidBrush hb(Gdiplus::Color(255,0xC4,0x2B,0x1C)); gfx.FillPath(&hb,&hp); }
      Gdiplus::Pen xpen(hc?Gdiplus::Color(255,255,255,255):Gdiplus::Color(255,0x5A,0x5A,0x5A),1.3f);
      const float mx=bx+bw/2.f,my=by+bh/2.f,k=5.f;
      gfx.DrawLine(&xpen,mx-k,my-k,mx+k,my+k);
      gfx.DrawLine(&xpen,mx+k,my-k,mx-k,my+k); }
    BitBlt(hdc,ps.rcPaint.left,ps.rcPaint.top,ps.rcPaint.right-ps.rcPaint.left,ps.rcPaint.bottom-ps.rcPaint.top,memDC,ps.rcPaint.left,ps.rcPaint.top,SRCCOPY);
    SelectObject(memDC,old); DeleteObject(bm); DeleteDC(memDC);
    EndPaint(hWnd,&ps);
}
// ── 한국어 조사·어미 떼기 ──────────────────────────────────────
// "에너지입니다", "에너지는", "에너지를" → "에너지" 로 합쳐 셈
static bool WC_AllHangul(const std::wstring& s)
{
    for(wchar_t c:s) if(c<0xAC00||c>0xD7A3) return false;
    return !s.empty();
}
static bool WC_EndsWith(const std::wstring& s,const wchar_t* suf,size_t n)
{
    return s.size()>n && s.compare(s.size()-n,n,suf)==0;
}
// 두 글자 이상 조사·어미: 떼어도 오해가 거의 없어 바로 뗌 (긴 것부터)
static const wchar_t* const g_wcSafeSuffix[] = {
    L"이었습니다",L"되었습니다",L"하였습니다",
    L"었습니다",L"았습니다",L"였습니다",L"겠습니다",L"했습니다",L"됐습니다",
    L"입니다",L"합니다",L"됩니다",L"습니다",L"하세요",L"하십시오",L"이라는",L"이라고",
    L"에서는",L"에서도",L"에서의",L"으로는",L"으로도",L"으로써",L"으로서",L"에게서",
    L"하였다",L"되었다",L"했으며",L"하였으며",L"하므로",L"하지만",L"이지만",
    L"하는",L"하고",L"하여",L"해서",L"하며",L"하면",L"했다",L"한다",L"하게",L"했던",L"하기",
    L"되는",L"되어",L"되고",L"되며",L"되면",L"된다",L"됐다",
    L"이다",L"이며",L"이고",L"이라",L"이란",L"이나",L"이든",L"이면",
    L"에서",L"으로",L"에게",L"에는",L"에도",L"에의",L"까지",L"부터",L"보다",L"처럼",
    L"마다",L"만큼",L"라는",L"라고",L"과의",L"와의",L"로서",L"로써",L"로는",L"로도",
    L"들은",L"들이",L"들을",L"들의",L"들과",L"들도",L"들에",
};
// 한 글자 조사. 세 글자 이상 단어 끝의 은·는·을·를·의·과·와·에 는 거의 항상 조사라 바로 뗌.
// 나머지(이·가·도 …)는 단어 끝 글자일 수도 있으므로(예: 고양이) 떼고 남은 말이
// 문서 다른 곳에도 나오거나, 다른 조사와 함께 두 번 이상 나올 때만 뗌
static const wchar_t g_wcStrongOne[] = L"은는을를의과와에";
static const wchar_t g_wcOneSuffix[] = L"은는이가을를의에와과도만로란나할한함된들";
// 동사·형용사 활용형: 떼고 나면 한 글자만 남는 경우(있습니다, 줄었습니다, 받으면 등) 불용어로 봄
static const wchar_t* const g_wcVerbEnd[] = {
    L"습니다",L"었습니다",L"았습니다",L"였습니다",L"겠습니다",L"으면",L"으며",L"어서",L"아서",
    L"었다",L"았다",L"는다",L"으니",L"었던",L"았던",L"어요",L"아요",L"으세요",
};

static std::map<std::wstring,int> WC_CountWords(const std::wstring& text,bool filterStop)
{
    // 1) 그대로 자르기
    std::map<std::wstring,int> rawFreq;
    std::wstring tok;
    auto flush=[&](){ if(tok.size()>=2) rawFreq[tok]++; tok.clear(); };
    for(wchar_t ch:text){
        bool isH=(ch>=0xAC00&&ch<=0xD7A3)||(ch>=0x3131&&ch<=0x3163);
        bool isL=(ch>=L'a'&&ch<=L'z')||(ch>=L'A'&&ch<=L'Z');
        bool isJ=(ch>=0x3040&&ch<=0x30FF)||(ch>=0x4E00&&ch<=0x9FFF);
        if(isH||isL||isJ) tok+=isL?(wchar_t)towlower(ch):ch;
        else flush();
    }
    flush();

    // 2) 확실한 조사·어미를 뗀 줄기 (한 글자 조사 판단의 근거로도 씀)
    auto stripSafe=[](const std::wstring& w)->std::wstring{
        if(!WC_AllHangul(w)) return w;
        for(const wchar_t* s:g_wcSafeSuffix){
            size_t n=wcslen(s);
            if(WC_EndsWith(w,s,n) && w.size()-n>=2) return w.substr(0,w.size()-n);
        }
        return w;
    };
    std::set<std::wstring> known;   // 문서에 실제로 나온 말(조사 뗀 것 포함)
    std::map<std::wstring,int> variants;   // 줄기 → 한 글자 조사가 붙은 서로 다른 형태 수
    for(const auto& kv:rawFreq){
        known.insert(kv.first); known.insert(stripSafe(kv.first));
        const std::wstring& w=kv.first;
        if(WC_AllHangul(w)&&w.size()>=3&&wcschr(g_wcOneSuffix,w.back())) variants[w.substr(0,w.size()-1)]++;
    }

    auto normalize=[&](const std::wstring& w)->std::wstring{
        if(!WC_AllHangul(w)) return w;
        std::wstring r=stripSafe(w);
        if(r!=w) return r;
        if(w.size()>=3 && wcschr(g_wcOneSuffix,w.back())){
            std::wstring stem=w.substr(0,w.size()-1);
            if(wcschr(g_wcStrongOne,w.back())||known.count(stem)||variants[stem]>=2) return stem;
            // "들" 뒤 조사: 패널들은 → 패널
            if(stem.size()>=3 && stem.back()==L'들' && known.count(stem.substr(0,stem.size()-1)))
                return stem.substr(0,stem.size()-1);
        }
        return w;
    };
    auto isVerbForm=[](const std::wstring& w){
        if(!WC_AllHangul(w)) return false;
        for(const wchar_t* s:g_wcVerbEnd){
            size_t n=wcslen(s);
            if(w.size()>=n && w.compare(w.size()-n,n,s)==0 && w.size()-n<=1) return true;
        }
        return false;
    };

    // 3) 합쳐서 세기
    std::map<std::wstring,int> freq;
    for(const auto& kv:rawFreq){
        if(filterStop && isVerbForm(kv.first)) continue;
        std::wstring w=normalize(kv.first);
        if(w.size()<2) continue;
        if(filterStop && g_wcStopwords.count(w)) continue;
        freq[w]+=kv.second;
    }
    return freq;
}

// 글자 모양 그대로 충돌을 검사하는 배치 (사각형이 아니라 실제 글자 픽셀 기준)
// → 단어 사이 빈틈에 작은 단어가 들어가 촘촘하고 둥근 구름 모양이 됨
static const Gdiplus::StringFormat* WC_Fmt()
{
    static Gdiplus::StringFormat* f=nullptr;
    if(!f){ f=Gdiplus::StringFormat::GenericTypographic()->Clone();
            f->SetFormatFlags(f->GetFormatFlags()|Gdiplus::StringFormatFlagsNoClip|Gdiplus::StringFormatFlagsMeasureTrailingSpaces); }
    return f;
}
static Gdiplus::FontStyle WC_Style(int px){ return px>=18?Gdiplus::FontStyleBold:Gdiplus::FontStyleRegular; }

// (x,y) = 회전 전 기준의 상자 왼쪽 위. 세로 단어는 아래→위로 읽히게 -90도
static void WC_DrawWord(Gdiplus::Graphics& g,const WCWordItem& it,Gdiplus::Font& font,Gdiplus::Brush& br,float x,float y)
{
    if(it.vertical){
        Gdiplus::GraphicsState st=g.Save();
        g.TranslateTransform(x,y+it.bw);
        g.RotateTransform(-90.f);
        g.DrawString(it.text.c_str(),-1,&font,Gdiplus::PointF(0.f,0.f),WC_Fmt(),&br);
        g.Restore(st);
    } else {
        g.DrawString(it.text.c_str(),-1,&font,Gdiplus::PointF(x,y),WC_Fmt(),&br);
    }
}

static bool WC_HasCJK(const std::wstring& s)
{
    for(wchar_t c:s) if(c>=0x1100) return true;
    return false;
}

// 단어 하나를 격자 칸 목록(글자가 덮는 칸 + 1칸 여백)으로 변환
static void WC_WordMask(WCWordItem& it,Gdiplus::FontFamily& ff,int& mw,int& mh,int& padX,std::vector<int>& cells)
{
    Gdiplus::Font font(&ff,(Gdiplus::REAL)it.fontSize,WC_Style(it.fontSize),Gdiplus::UnitPixel);
    Gdiplus::Bitmap tmp(1,1,PixelFormat32bppARGB);
    Gdiplus::Graphics mg(&tmp);
    Gdiplus::RectF bb; mg.MeasureString(it.text.c_str(),-1,&font,Gdiplus::PointF(0,0),WC_Fmt(),&bb);
    it.bw=std::ceil(bb.Width)+2.f; it.bh=std::ceil(bb.Height)+2.f;
    const float pw=it.vertical?it.bh:it.bw, ph=it.vertical?it.bw:it.bh;
    const int W=std::max(1,(int)pw), H=std::max(1,(int)ph);
    Gdiplus::Bitmap bmp(W,H,PixelFormat32bppARGB);
    { Gdiplus::Graphics g(&bmp); g.Clear(Gdiplus::Color(0,0,0,0));
      g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
      Gdiplus::SolidBrush b(Gdiplus::Color(255,0,0,0));
      WC_DrawWord(g,it,font,b,0.f,0.f); }
    // 가로 간격은 글자 크기에 비례 (큰 단어끼리 붙어 한 단어처럼 읽히지 않게)
    const int gx2=std::max(2,std::min(6,it.fontSize/10));
    padX=gx2;
    mw=(W+WC_CELL-1)/WC_CELL+gx2*2; mh=(H+WC_CELL-1)/WC_CELL+2;
    std::vector<unsigned char> raw((size_t)mw*mh,0);
    Gdiplus::BitmapData bd; Gdiplus::Rect lr(0,0,W,H);
    if(bmp.LockBits(&lr,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&bd)==Gdiplus::Ok){
        for(int y=0;y<H;++y){
            const BYTE* row=(const BYTE*)bd.Scan0+(size_t)y*bd.Stride;
            for(int x=0;x<W;++x) if(row[x*4+3]>48) raw[(size_t)(y/WC_CELL+1)*mw+(x/WC_CELL+gx2)]=1;
        }
        bmp.UnlockBits(&bd);
    }
    // 팽창 → 단어 사이 최소 간격 (옆 단어와 붙어 한 단어처럼 읽히지 않게 가로는 넓게)
    cells.clear();
    for(int y=0;y<mh;++y) for(int x=0;x<mw;++x){
        bool on=false;
        for(int dy=-1;dy<=1&&!on;++dy) for(int dx=-gx2;dx<=gx2&&!on;++dx){
            int xx=x+dx,yy=y+dy;
            if(xx>=0&&yy>=0&&xx<mw&&yy<mh&&raw[(size_t)yy*mw+xx]) on=true;
        }
        if(on) cells.push_back(y*mw+x);
    }
}

// 모두 배치했으면 true
static bool WC_PlaceWords(std::vector<WCWordItem>& items)
{
    const int GW=WC_CLOUD_W/WC_CELL, GH=WC_CLOUD_H/WC_CELL;
    std::vector<unsigned char> grid((size_t)GW*GH,0);
    Gdiplus::FontFamily ff(L"Malgun Gothic");
    const float aspect=(float)GW/(float)GH;
    const float maxR=(float)std::max(GW,GH);
    int failed=0;
    std::vector<int> cells;
    for(size_t i=0;i<items.size();++i){
        WCWordItem& it=items[i];
        int mw,mh,padX; WC_WordMask(it,ff,mw,mh,padX,cells);
        bool found=false;
        // 첫 단어는 정중앙, 나머지는 단어마다 시작 각도를 달리해 한쪽으로 쏠리지 않게
        float ang=(float)(rand()%628)/100.f, r=0.f;
        while(r<maxR){
            const int gx=(int)std::lround(GW*0.5f+r*aspect*0.5f*std::cos(ang)-mw*0.5f);
            const int gy=(int)std::lround(GH*0.5f+r*0.5f*std::sin(ang)-mh*0.5f);
            if(gx>=0&&gy>=0&&gx+mw<=GW&&gy+mh<=GH){
                bool hit=false;
                for(int c:cells){
                    const int cx=c%mw, cy=c/mw;
                    if(grid[(size_t)(gy+cy)*GW+(gx+cx)]){ hit=true; break; }
                }
                if(!hit){
                    for(int c:cells) grid[(size_t)(gy+c/mw)*GW+(gx+c%mw)]=1;
                    // 마스크에 테두리 여백이 있으므로 그림 위치는 그만큼 안쪽
                    const float px=(float)((gx+padX)*WC_CELL), py=(float)((gy+1)*WC_CELL);
                    it.rect=Gdiplus::RectF(px,py,it.vertical?it.bh:it.bw,it.vertical?it.bw:it.bh);
                    found=true; break;
                }
            }
            // 반지름이 커질수록 각도 간격을 줄여 바깥쪽도 촘촘히 탐색
            const float da=std::min(0.5f,1.2f/std::max(1.f,r));
            ang+=da; r+=0.35f*da;
        }
        if(!found){ it.rect=Gdiplus::RectF(-9999.f,-9999.f,0.f,0.f); ++failed;
                    if(i<5) return false; }   // 큰 단어가 안 들어가면 즉시 축소 재시도
    }
    return failed*20<= (int)items.size();   // 5% 넘게 빠지면 축소 재시도
}

static void WC_RenderWords(Gdiplus::Graphics& gfx,const std::vector<WCWordItem>& items)
{
    Gdiplus::FontFamily ff(L"Malgun Gothic");
    for(const auto& it:items){
        if(it.rect.X<-100.f) continue;
        Gdiplus::Font font(&ff,(Gdiplus::REAL)it.fontSize,WC_Style(it.fontSize),Gdiplus::UnitPixel);
        Gdiplus::SolidBrush br(Gdiplus::Color(255,(BYTE)((it.color>>16)&0xFF),(BYTE)((it.color>>8)&0xFF),(BYTE)(it.color&0xFF)));
        WC_DrawWord(gfx,it,font,br,it.rect.X,it.rect.Y);
    }
}

static void WC_Build(WCState* s)
{
    if(!s->doc) return;
    bool allPages=(SendMessageW(s->hChkAll,BM_GETCHECK,0,0)==BST_CHECKED);
    int fromPage=1,toPage=s->pageCount;
    if(!allPages){
        wchar_t buf[16];
        fromPage=(int)SendMessageW(s->hEditFrom,WCM_GETVAL,0,0);
        toPage  =(int)SendMessageW(s->hEditTo,  WCM_GETVAL,0,0);
        fromPage=std::max(1,std::min(fromPage,s->pageCount));
        toPage  =std::max(fromPage,std::min(toPage,s->pageCount));
    }
    std::wstring fullText; fullText.reserve(65536);
    for(int pi=fromPage-1;pi<toPage;++pi){
        FPDF_PAGE page=FPDF_LoadPage(s->doc,pi); if(!page) continue;
        FPDF_TEXTPAGE tp=FPDFText_LoadPage(page);
        if(tp){
            int n=FPDFText_CountChars(tp);
            if(n>0){
                std::wstring buf2((size_t)n+1,L'\0');
                FPDFText_GetText(tp,0,n,reinterpret_cast<unsigned short*>(&buf2[0]));
                buf2.resize((size_t)n); fullText+=buf2; fullText+=L' ';
            }
            FPDFText_ClosePage(tp);
        }
        FPDF_ClosePage(page);
    }
    if(fullText.empty()){ CleanPopup::Show(s->hDlg,LS(STR_WC_TITLE),LS(STR_WC_NO_TEXT)); return; }
    bool filterStop=(SendMessageW(s->hChkStop,BM_GETCHECK,0,0)==BST_CHECKED);
    int  maxWords  =(int)SendMessageW(s->hSlider,WCM_GETVAL,0,0);
    int  palIdx    =(int)SendMessageW(s->hCombo, CB_GETCURSEL,0,0);
    if(palIdx<0) palIdx=0;
    const WCPalette& pal=g_wcPalettes[palIdx];
    auto freq=WC_CountWords(fullText,filterStop);
    if(freq.empty()){ CleanPopup::Show(s->hDlg,LS(STR_WC_TITLE),LS(STR_WC_NO_TEXT)); return; }
    std::vector<std::pair<int,std::wstring>> sorted; sorted.reserve(freq.size());
    for(const auto& kv:freq) sorted.push_back({kv.second,kv.first});
    std::sort(sorted.rbegin(),sorted.rend());
    if((int)sorted.size()>maxWords) sorted.resize((size_t)maxWords);
    int maxFreq=sorted.front().first,minFreq=sorted.back().first;
    s->words.clear();
    for(int i=0;i<(int)sorted.size();++i){
        WCWordItem w; w.text=sorted[i].second; w.freq=sorted[i].first; w.fontSize=0; w.vertical=false;
        s->words.push_back(w);
    }
    // 글자 크기: 빈도 제곱근 비례. 다 안 들어가면 조금씩 줄여 다시 배치
    float maxPx=104.f;
    const float minPx=12.f;
    for(int attempt=0;attempt<8;++attempt){
        srand(42);   // 같은 문서·설정이면 같은 결과
        for(int i=0;i<(int)s->words.size();++i){
            WCWordItem& w=s->words[i];
            float t=(maxFreq==minFreq)?0.5f:(float)(w.freq-minFreq)/(float)(maxFreq-minFreq);
            t=sqrtf(t);
            w.fontSize=(int)(minPx+t*(maxPx-minPx));
            // 순위가 높을수록 진한 색, 낮을수록 배경 쪽으로 살짝 옅게 (투명도 대신 섞어서 겹침 없음)
            DWORD c=pal.colors[(size_t)i%pal.colors.size()];
            float fade=(1.f-t)*0.30f;
            auto mix=[&](int sh){ int v=(int)((c>>sh)&0xFF); return (DWORD)(v+(int)((255-v)*fade)); };
            w.color=(mix(16)<<16)|(mix(8)<<8)|mix(0);
            // 세로 단어는 한글·한자에선 읽기 어려워 영문 단어에만, 상위 3개는 가로 고정
            w.vertical=(i>=3)&&!WC_HasCJK(w.text)&&((rand()%10)<3);
        }
        if(WC_PlaceWords(s->words)) break;
        maxPx*=0.87f;
    }
    delete s->pBmp;
    s->pBmp=new Gdiplus::Bitmap(WC_CLOUD_W*WC_SS,WC_CLOUD_H*WC_SS,PixelFormat32bppARGB);
    { Gdiplus::Graphics gfx(s->pBmp);
      gfx.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
      gfx.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
      gfx.Clear(Gdiplus::Color(255,255,255,255));
      gfx.ScaleTransform((float)WC_SS,(float)WC_SS);
      WC_RenderWords(gfx,s->words);
    }
    wchar_t statBuf[256];
    swprintf_s(statBuf,256,LS(STR_WC_STAT_FMT),(int)s->words.size(),
        s->words.empty()?L"":s->words[0].text.c_str(),
        s->words.empty()?0:s->words[0].freq);
    SetWindowTextW(s->hLblStat,statBuf);
    InvalidateRect(s->hCanvas,nullptr,TRUE);
}

static bool WC_GetEncoderClsid(const WCHAR* mime,CLSID* out)
{
    UINT num=0,sz=0; Gdiplus::GetImageEncodersSize(&num,&sz); if(!sz) return false;
    auto* info=(Gdiplus::ImageCodecInfo*)malloc(sz); if(!info) return false;
    Gdiplus::GetImageEncoders(num,sz,info); bool found=false;
    for(UINT i=0;i<num;++i) if(wcscmp(info[i].MimeType,mime)==0){*out=info[i].Clsid;found=true;break;}
    free(info); return found;
}
static void WC_Save(WCState* s)
{
    if(!s->pBmp) return;
    wchar_t path[MAX_PATH]=L"wordcloud.png";
    OPENFILENAMEW ofn{}; ofn.lStructSize=sizeof(ofn); ofn.hwndOwner=s->hDlg;
    ofn.lpstrFilter=L"PNG\0*.png\0All\0*.*\0"; ofn.lpstrFile=path; ofn.nMaxFile=MAX_PATH;
    ofn.Flags=OFN_OVERWRITEPROMPT; ofn.lpstrDefExt=L"png";
    if(!GetSaveFileNameW(&ofn)) return;
    CLSID clsid; if(!WC_GetEncoderClsid(L"image/png",&clsid)) return;
    s->pBmp->Save(path,&clsid);
}
static LRESULT CALLBACK WC_CanvasProc(HWND hWnd,UINT msg,WPARAM wParam,LPARAM lParam)
{
    if(msg==WM_ERASEBKGND) return 1;
    if(msg==WM_PAINT){
        PAINTSTRUCT ps2; HDC hdcWin=BeginPaint(hWnd,&ps2);
        RECT rc; GetClientRect(hWnd,&rc);
        HDC hdc2=CreateCompatibleDC(hdcWin);
        HBITMAP hMemBm=CreateCompatibleBitmap(hdcWin,rc.right>0?rc.right:1,rc.bottom>0?rc.bottom:1);
        HBITMAP hMemOld=(HBITMAP)SelectObject(hdc2,hMemBm);
        { HBRUSH w=CreateSolidBrush(RGB(255,255,255)); FillRect(hdc2,&rc,w); DeleteObject(w); }
        HPEN   hPen =CreatePen(PS_SOLID,1,RGB(218,218,218));
        HBRUSH hBrsh=CreateSolidBrush(g_wc&&g_wc->pBmp?RGB(255,255,255):RGB(248,249,250));
        HPEN   hOP=(HPEN)  SelectObject(hdc2,hPen);
        HBRUSH hOB=(HBRUSH)SelectObject(hdc2,hBrsh);
        RoundRect(hdc2,rc.left,rc.top,rc.right,rc.bottom,8,8);
        SelectObject(hdc2,hOP); DeleteObject(hPen);
        SelectObject(hdc2,hOB); DeleteObject(hBrsh);
        if(g_wc&&g_wc->pBmp){
            Gdiplus::Graphics gfx2(hdc2);
            gfx2.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            int cw=rc.right-1,ch=rc.bottom-1;
            float sx=(float)cw/WC_CLOUD_W,sy=(float)ch/WC_CLOUD_H,sc=sx<sy?sx:sy;
            gfx2.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
            int dw=(int)(WC_CLOUD_W*sc),dh=(int)(WC_CLOUD_H*sc);
            gfx2.DrawImage(g_wc->pBmp,(cw-dw)/2+1,(ch-dh)/2+1,dw,dh);
        } else {
            SetTextColor(hdc2,RGB(160,160,170)); SetBkMode(hdc2,TRANSPARENT);
            HFONT hFont=CreateFontW(16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
            HFONT hOF=(HFONT)SelectObject(hdc2,hFont);
            DrawTextW(hdc2,LS(STR_WC_HINT),-1,&rc,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            SelectObject(hdc2,hOF); DeleteObject(hFont);
        }
        BitBlt(hdcWin,0,0,rc.right,rc.bottom,hdc2,0,0,SRCCOPY);
        SelectObject(hdc2,hMemOld); DeleteObject(hMemBm); DeleteDC(hdc2);
        EndPaint(hWnd,&ps2); return 0;
    }
    return (g_wc&&g_wc->origCanvas)?CallWindowProcW(g_wc->origCanvas,hWnd,msg,wParam,lParam):DefWindowProcW(hWnd,msg,wParam,lParam);
}

struct WCCtlData { int v=0,mn=0,mx=100,hot=0; bool drag=false,track=false; };

static void WC_RoundPath(Gdiplus::GraphicsPath& p,float x,float y,float w,float h,float r)
{
    p.AddArc(x,y,r*2,r*2,180.f,90.f); p.AddArc(x+w-r*2,y,r*2,r*2,270.f,90.f);
    p.AddArc(x+w-r*2,y+h-r*2,r*2,r*2,0.f,90.f); p.AddArc(x,y+h-r*2,r*2,r*2,90.f,90.f);
    p.CloseFigure();
}
static void WC_CtlTrack(HWND hWnd,WCCtlData* c)
{
    if(!c->track){ TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,hWnd,0}; TrackMouseEvent(&t); c->track=true; }
}
template<class F> static void WC_CtlPaint(HWND hWnd,F fn)
{
    PAINTSTRUCT ps; HDC hdc=BeginPaint(hWnd,&ps);
    RECT rc; GetClientRect(hWnd,&rc);
    HDC m=CreateCompatibleDC(hdc); HBITMAP bm=CreateCompatibleBitmap(hdc,rc.right,rc.bottom);
    HBITMAP old=(HBITMAP)SelectObject(m,bm);
    { Gdiplus::Graphics g(m);
      g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
      g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
      g.Clear(Gdiplus::Color(255,255,255,255));
      fn(g,(float)rc.right,(float)rc.bottom); }
    BitBlt(hdc,0,0,rc.right,rc.bottom,m,0,0,SRCCOPY);
    SelectObject(m,old); DeleteObject(bm); DeleteDC(m);
    EndPaint(hWnd,&ps);
}
static LRESULT CALLBACK WC_StepperProc(HWND hWnd,UINT msg,WPARAM wp,LPARAM lp)
{
    WCCtlData* c=(WCCtlData*)GetWindowLongPtrW(hWnd,GWLP_USERDATA);
    auto setv=[&](int v){ v=std::max(c->mn,std::min(c->mx,v)); if(v!=c->v){ c->v=v; InvalidateRect(hWnd,nullptr,FALSE);} };
    auto hit=[&](int x){ RECT r; GetClientRect(hWnd,&r); int h=r.bottom; return x<h?1:(x>=r.right-h?2:0); };
    switch(msg){
    case WM_NCCREATE: SetWindowLongPtrW(hWnd,GWLP_USERDATA,(LONG_PTR)new WCCtlData()); break;
    case WM_NCDESTROY: delete c; SetWindowLongPtrW(hWnd,GWLP_USERDATA,0); break;
    case WM_ERASEBKGND: return 1;
    case WCM_SETRANGE: if(c){ c->mn=(int)wp; c->mx=(int)lp; setv(c->v); } return 0;
    case WCM_SETVAL: if(c) setv((int)wp); return 0;
    case WCM_GETVAL: return c?c->v:0;
    case WM_ENABLE: InvalidateRect(hWnd,nullptr,FALSE); return 0;
    case WM_MOUSEMOVE: if(c&&IsWindowEnabled(hWnd)){ WC_CtlTrack(hWnd,c); int h=hit(GET_X_LPARAM(lp)); if(h!=c->hot){ c->hot=h; InvalidateRect(hWnd,nullptr,FALSE);} } return 0;
    case WM_MOUSELEAVE: if(c){ c->track=false; c->hot=0; InvalidateRect(hWnd,nullptr,FALSE);} return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
        if(c&&IsWindowEnabled(hWnd)){ int h=hit(GET_X_LPARAM(lp)); if(h==1) setv(c->v-1); else if(h==2) setv(c->v+1); }
        return 0;
    case WM_MOUSEWHEEL:
        if(c&&IsWindowEnabled(hWnd)) setv(c->v+(GET_WHEEL_DELTA_WPARAM(wp)>0?1:-1));
        return 0;
    case WM_PAINT: {
        if(!c) break;
        bool en=IsWindowEnabled(hWnd)!=0;
        WC_CtlPaint(hWnd,[&](Gdiplus::Graphics& g,float w,float h){
            Gdiplus::GraphicsPath p; WC_RoundPath(p,0.5f,0.5f,w-1.f,h-1.f,5.f);
            Gdiplus::SolidBrush bg(en?Gdiplus::Color(255,255,255,255):Gdiplus::Color(255,246,246,246));
            g.FillPath(&bg,&p);
            if(en&&c->hot){ Gdiplus::SolidBrush hb(Gdiplus::Color(255,230,240,252));
                Gdiplus::GraphicsPath hp; float bw=h;
                if(c->hot==1) WC_RoundPath(hp,1.f,1.f,bw,h-2.f,4.f); else WC_RoundPath(hp,w-bw-1.f,1.f,bw,h-2.f,4.f);
                g.FillPath(&hb,&hp); }
            Gdiplus::Pen bp(en?Gdiplus::Color(255,200,200,205):Gdiplus::Color(255,226,226,226),1.f);
            g.DrawPath(&bp,&p);
            Gdiplus::Color sc=en?Gdiplus::Color(255,70,70,70):Gdiplus::Color(255,190,190,190);
            Gdiplus::Pen sp(sc,1.6f); float cy=h/2.f,r=4.f;
            g.DrawLine(&sp,h/2.f-r,cy,h/2.f+r,cy);
            float px=w-h/2.f; g.DrawLine(&sp,px-r,cy,px+r,cy); g.DrawLine(&sp,px,cy-r,px,cy+r);
            wchar_t t[16]; swprintf_s(t,16,L"%d",c->v);
            Gdiplus::FontFamily ff(L"Segoe UI"); Gdiplus::Font f(&ff,9.f,Gdiplus::FontStyleRegular,Gdiplus::UnitPoint);
            Gdiplus::SolidBrush tb(sc); Gdiplus::StringFormat sf;
            sf.SetAlignment(Gdiplus::StringAlignmentCenter); sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            g.DrawString(t,-1,&f,Gdiplus::RectF(h,0,w-h*2,h),&sf,&tb);
        });
        return 0; }
    }
    return DefWindowProcW(hWnd,msg,wp,lp);
}
static LRESULT CALLBACK WC_SliderProc(HWND hWnd,UINT msg,WPARAM wp,LPARAM lp)
{
    WCCtlData* c=(WCCtlData*)GetWindowLongPtrW(hWnd,GWLP_USERDATA);
    const float X0=9.f,TXT=36.f;
    auto trackW=[&](){ RECT r; GetClientRect(hWnd,&r); return (float)r.right-TXT-X0*2; };
    auto setv=[&](int v){ v=std::max(c->mn,std::min(c->mx,v)); if(v!=c->v){ c->v=v; InvalidateRect(hWnd,nullptr,FALSE);} };
    auto fromX=[&](int x){ float tw=trackW(); float t=tw>0?((float)x-X0)/tw:0.f; t=std::max(0.f,std::min(1.f,t)); setv(c->mn+(int)(t*(c->mx-c->mn)+0.5f)); };
    switch(msg){
    case WM_NCCREATE: SetWindowLongPtrW(hWnd,GWLP_USERDATA,(LONG_PTR)new WCCtlData()); break;
    case WM_NCDESTROY: delete c; SetWindowLongPtrW(hWnd,GWLP_USERDATA,0); break;
    case WM_ERASEBKGND: return 1;
    case WCM_SETRANGE: if(c){ c->mn=(int)wp; c->mx=(int)lp; setv(c->v); } return 0;
    case WCM_SETVAL: if(c) setv((int)wp); return 0;
    case WCM_GETVAL: return c?c->v:0;
    case WM_MOUSEMOVE: if(c){ WC_CtlTrack(hWnd,c); if(c->drag) fromX(GET_X_LPARAM(lp)); if(!c->hot){ c->hot=1; InvalidateRect(hWnd,nullptr,FALSE);} } return 0;
    case WM_MOUSELEAVE: if(c){ c->track=false; c->hot=0; InvalidateRect(hWnd,nullptr,FALSE);} return 0;
    case WM_LBUTTONDOWN: if(c){ c->drag=true; SetCapture(hWnd); fromX(GET_X_LPARAM(lp)); InvalidateRect(hWnd,nullptr,FALSE);} return 0;
    case WM_LBUTTONUP: if(c&&c->drag){ c->drag=false; ReleaseCapture(); InvalidateRect(hWnd,nullptr,FALSE);} return 0;
    case WM_CAPTURECHANGED: if(c&&c->drag){ c->drag=false; InvalidateRect(hWnd,nullptr,FALSE);} return 0;
    case WM_MOUSEWHEEL: if(c) setv(c->v+(GET_WHEEL_DELTA_WPARAM(wp)>0?5:-5)); return 0;
    case WM_PAINT: {
        if(!c) break;
        WC_CtlPaint(hWnd,[&](Gdiplus::Graphics& g,float w,float h){
            float tw=w-TXT-X0*2,cy=h/2.f;
            float t=(c->mx>c->mn)?(float)(c->v-c->mn)/(float)(c->mx-c->mn):0.f;
            Gdiplus::SolidBrush tr(Gdiplus::Color(255,224,226,230));
            Gdiplus::GraphicsPath tp; WC_RoundPath(tp,X0,cy-2.f,tw,4.f,2.f); g.FillPath(&tr,&tp);
            if(t>0.f){ Gdiplus::SolidBrush fb(Gdiplus::Color(255,0x00,0x5F,0xB8));
                Gdiplus::GraphicsPath fp; WC_RoundPath(fp,X0,cy-2.f,std::max(4.f,tw*t),4.f,2.f); g.FillPath(&fb,&fp); }
            float tx=X0+tw*t,rad=(c->drag||c->hot)?8.f:7.f;
            Gdiplus::SolidBrush sh(Gdiplus::Color(40,0,0,0)); g.FillEllipse(&sh,tx-rad,cy-rad+1.f,rad*2,rad*2);
            Gdiplus::SolidBrush th(Gdiplus::Color(255,255,255,255)); g.FillEllipse(&th,tx-rad,cy-rad,rad*2,rad*2);
            Gdiplus::Pen tpn(Gdiplus::Color(255,0x00,0x5F,0xB8),2.f); g.DrawEllipse(&tpn,tx-rad+1.f,cy-rad+1.f,rad*2-2.f,rad*2-2.f);
            wchar_t s[16]; swprintf_s(s,16,L"%d",c->v);
            Gdiplus::FontFamily ff(L"Segoe UI"); Gdiplus::Font f(&ff,9.f,Gdiplus::FontStyleRegular,Gdiplus::UnitPoint);
            Gdiplus::SolidBrush tb(Gdiplus::Color(255,70,70,70)); Gdiplus::StringFormat sf;
            sf.SetAlignment(Gdiplus::StringAlignmentFar); sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            g.DrawString(s,-1,&f,Gdiplus::RectF(w-TXT,0,TXT,h),&sf,&tb);
        });
        return 0; }
    }
    return DefWindowProcW(hWnd,msg,wp,lp);
}

static void WC_UpdateRangeEnabled(WCState* s)
{
    bool all=(SendMessageW(s->hChkAll,BM_GETCHECK,0,0)==BST_CHECKED);
    EnableWindow(s->hEditFrom,!all);
    EnableWindow(s->hEditTo,  !all);
}

static LRESULT CALLBACK WC_DlgProc(HWND hWnd,UINT msg,WPARAM wParam,LPARAM lParam)
{
    WCState* s=g_wc;
    switch(msg){
    case WM_CREATE:{
        s=g_wc; if(!s) break;
        s->hDlg=hWnd;
        HFONT hFont=CreateFontW(-MulDiv(9,GetDeviceCaps(GetDC(nullptr),LOGPIXELSY),72),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_SWISS,L"Segoe UI");
        auto mkLabel=[&](const wchar_t* t,int x,int y,int w2,int h)->HWND{
            HWND hw=CreateWindowW(L"STATIC",t,WS_CHILD|WS_VISIBLE,x,y,w2,h,hWnd,nullptr,nullptr,nullptr);
            SendMessageW(hw,WM_SETFONT,(WPARAM)hFont,TRUE); return hw; };
        s->hCanvas=CreateWindowExW(0,L"STATIC",L"",WS_CHILD|WS_VISIBLE|SS_OWNERDRAW,WC_PAD,WC_TOP_H,WC_CLOUD_W,WC_CLOUD_H,hWnd,(HMENU)(INT_PTR)WC_ID_CANVAS,nullptr,nullptr);
        s->origCanvas=(WNDPROC)SetWindowLongPtrW(s->hCanvas,GWLP_WNDPROC,(LONG_PTR)WC_CanvasProc);
        int row1Y=WC_TOP_H+WC_CLOUD_H+8,cx=WC_PAD;
        s->hChkAll=CreateWindowW(L"BUTTON",LS(STR_WC_ALL_PAGES),WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,cx,row1Y,100,WC_CTL_H,hWnd,(HMENU)(INT_PTR)WC_ID_CHK_ALLPAGES,nullptr,nullptr);
        SendMessageW(s->hChkAll,WM_SETFONT,(WPARAM)hFont,TRUE); SendMessageW(s->hChkAll,BM_SETCHECK,BST_CHECKED,0); cx+=108;
        mkLabel(LS(STR_WC_FROM),cx,row1Y+4,30,18); cx+=32;
        s->hEditFrom=CreateWindowW(L"PlainWCStepper",L"",WS_CHILD|WS_VISIBLE,cx,row1Y,84,WC_CTL_H,hWnd,(HMENU)(INT_PTR)WC_ID_EDIT_FROM,nullptr,nullptr);
        SendMessageW(s->hEditFrom,WCM_SETRANGE,1,s->pageCount); SendMessageW(s->hEditFrom,WCM_SETVAL,1,0); cx+=92;
        mkLabel(LS(STR_WC_TO),cx,row1Y+4,24,18); cx+=26;
        s->hEditTo=CreateWindowW(L"PlainWCStepper",L"",WS_CHILD|WS_VISIBLE,cx,row1Y,84,WC_CTL_H,hWnd,(HMENU)(INT_PTR)WC_ID_EDIT_TO,nullptr,nullptr);
        SendMessageW(s->hEditTo,WCM_SETRANGE,1,s->pageCount); SendMessageW(s->hEditTo,WCM_SETVAL,s->pageCount,0); cx+=92; cx+=14;
        mkLabel(LS(STR_WC_PALETTE),cx,row1Y+4,36,18); cx+=38;
        s->hCombo=CreateWindowW(L"COMBOBOX",L"",WS_CHILD|WS_VISIBLE|CBS_DROPDOWNLIST|WS_VSCROLL,cx,row1Y,120,120,hWnd,(HMENU)(INT_PTR)WC_ID_COMBO_PALETTE,nullptr,nullptr);
        SendMessageW(s->hCombo,WM_SETFONT,(WPARAM)hFont,TRUE);
        for(const auto& p:g_wcPalettes) SendMessageW(s->hCombo,CB_ADDSTRING,0,(LPARAM)p.name);
        SendMessageW(s->hCombo,CB_SETCURSEL,0,0); cx+=128; cx+=14;
        mkLabel(LS(STR_WC_MAX_WORDS),cx,row1Y+4,60,18); cx+=62;
        s->hSlider=CreateWindowW(L"PlainWCSlider",L"",WS_CHILD|WS_VISIBLE,cx,row1Y,170,WC_CTL_H,hWnd,(HMENU)(INT_PTR)WC_ID_SLIDER_MAXW,nullptr,nullptr);
        SendMessageW(s->hSlider,WCM_SETRANGE,10,100); SendMessageW(s->hSlider,WCM_SETVAL,50,0);
        int row2Y=row1Y+WC_CTL_H+8;
        s->hChkStop=CreateWindowW(L"BUTTON",LS(STR_WC_STOPWORD),WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,WC_PAD,row2Y,220,WC_CTL_H,hWnd,(HMENU)(INT_PTR)WC_ID_CHK_STOPWORD,nullptr,nullptr);
        SendMessageW(s->hChkStop,WM_SETFONT,(WPARAM)hFont,TRUE); SendMessageW(s->hChkStop,BM_SETCHECK,BST_CHECKED,0);
        s->hLblStat=CreateWindowW(L"STATIC",L"",WS_CHILD|WS_VISIBLE|SS_LEFTNOWORDWRAP,WC_PAD+228,row2Y,380,WC_CTL_H,hWnd,(HMENU)(INT_PTR)WC_ID_LBL_STAT,nullptr,nullptr);
        SendMessageW(s->hLblStat,WM_SETFONT,(WPARAM)hFont,TRUE);
        WC_UpdateRangeEnabled(s);
        break; }
    case WM_NCCALCSIZE:
        if(wParam){
            // 크기가 바뀔 때만 전체를 다시 그림. 위치만 바뀔 때(등장 애니메이션·창 끌기)까지
            // 다시 그리게 하면 매 프레임 창 전체가 무효화되어 움직임이 끊겨 보임
            const NCCALCSIZE_PARAMS* p=(const NCCALCSIZE_PARAMS*)lParam;
            const RECT& nr=p->rgrc[0]; const RECT& orr=p->rgrc[1];
            const bool sized=(nr.right-nr.left)!=(orr.right-orr.left)||(nr.bottom-nr.top)!=(orr.bottom-orr.top);
            return sized?WVR_REDRAW:0;
        }
        break;
    case WM_GETMINMAXINFO: {
        MINMAXINFO* mm=(MINMAXINFO*)lParam;
        mm->ptMinTrackSize.x=640; mm->ptMinTrackSize.y=WC_TOP_H+220+WC_BOT_H;
        return 0; }
    case WM_SIZE: {
        if(wParam==SIZE_MINIMIZED) break;
        int nw=LOWORD(lParam), nh=HIWORD(lParam);
        if(nw<=0||nh<=0) break;
        int dy=nh-g_wcH;
        g_wcW=nw; g_wcH=nh;
        if(s&&s->hCanvas){
            if(dy!=0){
                for(HWND c=GetWindow(hWnd,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)){
                    if(c==s->hCanvas) continue;
                    RECT r; GetWindowRect(c,&r); POINT p={r.left,r.top}; ScreenToClient(hWnd,&p);
                    SetWindowPos(c,nullptr,p.x,p.y+dy,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
                }
            }
            SetWindowPos(s->hCanvas,nullptr,WC_PAD,WC_TOP_H,nw-WC_PAD*2,nh-WC_TOP_H-WC_BOT_H,SWP_NOZORDER|SWP_NOACTIVATE);
        }
        RedrawWindow(hWnd,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_UPDATENOW);
        break; }
    case WM_NCHITTEST: {
        POINT pt={GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
        RECT wr; GetWindowRect(hWnd,&wr);
        const int B=6;
        bool L=pt.x<wr.left+B, R=pt.x>=wr.right-B, T=pt.y<wr.top+B, Bt=pt.y>=wr.bottom-B;
        if(T&&L) return HTTOPLEFT;   if(T&&R) return HTTOPRIGHT;
        if(Bt&&L) return HTBOTTOMLEFT; if(Bt&&R) return HTBOTTOMRIGHT;
        if(L) return HTLEFT; if(R) return HTRIGHT; if(T) return HTTOP; if(Bt) return HTBOTTOM;
        ScreenToClient(hWnd,&pt);
        RECT xr=WC_CloseBtnRect();
        if(PtInRect(&xr,pt)) return HTCLIENT;
        if(pt.y<WC_TOP_H) return HTCAPTION;
        return HTCLIENT;
    }
    case WM_PAINT: WC_DrawDialog(hWnd); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_CTLCOLORSTATIC: case WM_CTLCOLORBTN:
        SetBkMode((HDC)wParam,TRANSPARENT); SetTextColor((HDC)wParam,RGB(40,40,40));
        return (LRESULT)GetStockObject(WHITE_BRUSH);
    case WM_COMMAND:
        if(LOWORD(wParam)==WC_ID_CHK_ALLPAGES&&s) WC_UpdateRangeEnabled(s);
        break;
    case WM_LBUTTONDOWN:
        if(s){ POINT pt={GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
            RECT gr=WC_GenBtnRect(),sr2=WC_SaveBtnRect(),xr=WC_CloseBtnRect();
            if(PtInRect(&xr, pt)){DestroyWindow(hWnd);return 0;}
            if(PtInRect(&gr, pt)) WC_Build(s);
            if(PtInRect(&sr2,pt)) WC_Save(s); }
        break;
    case WM_MOUSEMOVE:
        if(s){ POINT pt={GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
            RECT gr=WC_GenBtnRect(),sr2=WC_SaveBtnRect(),xr=WC_CloseBtnRect();
            bool hg=!!PtInRect(&gr,pt),hs=!!PtInRect(&sr2,pt),hc=!!PtInRect(&xr,pt);
            if(hg!=s->hoverGenerate){ s->hoverGenerate=hg; InvalidateRect(hWnd,&gr,FALSE); }
            if(hs!=s->hoverSave)    { s->hoverSave=hs;     InvalidateRect(hWnd,&sr2,FALSE); }
            if(hc!=s->hoverClose)   { s->hoverClose=hc;    InvalidateRect(hWnd,&xr,FALSE); } }
        break;
    case WM_MOUSELEAVE:
        if(s){ RECT gr=WC_GenBtnRect(),sr2=WC_SaveBtnRect(),xr=WC_CloseBtnRect();
            if(s->hoverGenerate){ s->hoverGenerate=false; InvalidateRect(hWnd,&gr,FALSE); }
            if(s->hoverSave)    { s->hoverSave=false;     InvalidateRect(hWnd,&sr2,FALSE); }
            if(s->hoverClose)   { s->hoverClose=false;    InvalidateRect(hWnd,&xr,FALSE); } }
        break;
    case WM_KEYDOWN:
        if(wParam==VK_ESCAPE){DestroyWindow(hWnd);return 0;} break;
    case WM_DESTROY:
        if(s){ delete s->pBmp; s->pBmp=nullptr;
            ULONG_PTR tok=s->gdipToken;
            if(s->pDone)*s->pDone=true;
            delete s; g_wc=nullptr;
            Gdiplus::GdiplusShutdown(tok); }
        {
            HWND hPar = GetParent(hWnd);
            if (hPar) { SetForegroundWindow(hPar); SetFocus(hPar); }
        }
        break;
    }
    return DefWindowProcW(hWnd,msg,wParam,lParam);
}
void ShowWordCloudDialog(HWND hParent,FPDF_DOCUMENT doc,int pageCount)
{
    if(!doc){ CleanPopup::Show(hParent,LS(STR_WC_TITLE),LS(STR_WC_NO_DOC)); return; }
    if(g_wc&&g_wc->hDlg&&IsWindow(g_wc->hDlg)){SetForegroundWindow(g_wc->hDlg);return;}
    WCState* s=new WCState(); s->doc=doc; s->pageCount=pageCount;
    Gdiplus::GdiplusStartupInput gsi{};
    Gdiplus::GdiplusStartup(&s->gdipToken,&gsi,nullptr);
    g_wc=s;
    static bool registered=false;
    if(!registered){
        INITCOMMONCONTROLSEX icex{sizeof(icex),ICC_BAR_CLASSES}; InitCommonControlsEx(&icex);
        WNDCLASSEXW wc{}; wc.cbSize=sizeof(wc); wc.style=0;
        wc.lpfnWndProc=WC_DlgProc; wc.hInstance=GetModuleHandleW(nullptr);
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
        wc.hbrBackground=(HBRUSH)GetStockObject(WHITE_BRUSH);
        wc.lpszClassName=L"PlainWCDlg"; wc.hIcon=LoadIcon(nullptr,IDI_APPLICATION);
        RegisterClassExW(&wc);
        WNDCLASSEXW cc{}; cc.cbSize=sizeof(cc); cc.hInstance=wc.hInstance; cc.hCursor=LoadCursor(nullptr,IDC_HAND);
        cc.lpfnWndProc=WC_StepperProc; cc.lpszClassName=L"PlainWCStepper"; RegisterClassExW(&cc);
        cc.hCursor=LoadCursor(nullptr,IDC_ARROW); cc.lpfnWndProc=WC_SliderProc; cc.lpszClassName=L"PlainWCSlider"; RegisterClassExW(&cc);
        registered=true;
    }
    RECT pr; GetWindowRect(hParent,&pr);
    int cx2=pr.left+(pr.right-pr.left)/2, cy2=pr.top+(pr.bottom-pr.top)/2;
    g_wcW=WC_DLG_W; g_wcH=WC_DLG_H;
    HWND hWnd=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_LAYERED,L"PlainWCDlg",LS(STR_WC_TITLE),
        WS_POPUP|WS_CLIPCHILDREN,   // 크기 조절 테두리는 등장 애니메이션이 끝난 뒤에 붙임
        cx2-WC_DLG_W/2,cy2-WC_DLG_H/2,WC_DLG_W,WC_DLG_H,
        hParent,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!hWnd){ Gdiplus::GdiplusShutdown(s->gdipToken); delete s; g_wc=nullptr; return; }
    DWORD cornerPref=2; DwmSetWindowAttribute(hWnd,33,&cornerPref,sizeof(cornerPref));
    MARGINS margins={1,1,1,1}; DwmExtendFrameIntoClientArea(hWnd,&margins);
    PopupAnim::Show(hWnd);   // 아래에서 살짝 떠오르며 나타남
    // 크기 조절 테두리(WS_THICKFRAME)가 있는 채로 창을 움직이면 DWM이 내용을 테두리만큼
    // 어긋나게 그렸다가 끝에서 제자리로 튐 → 애니메이션 뒤에 붙임 (WM_NCCALCSIZE로 겉모습은 그대로)
    SetWindowLongPtrW(hWnd,GWL_STYLE,GetWindowLongPtrW(hWnd,GWL_STYLE)|WS_THICKFRAME);
    SetWindowPos(hWnd,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
    UpdateWindow(hWnd);
    bool done=false; s->pDone=&done;
    MSG msgLoop{};
    while(!done&&GetMessageW(&msgLoop,nullptr,0,0)>0){
        if(!IsWindow(hWnd)||!IsDialogMessageW(hWnd,&msgLoop)){
            TranslateMessage(&msgLoop); DispatchMessageW(&msgLoop);
        }
    }
}