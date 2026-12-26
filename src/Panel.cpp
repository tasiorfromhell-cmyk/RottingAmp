#include "Panel.h"
#include <cmath>
#ifdef ROT_HAS_BANNER
 #include <StudioArt.h>
#endif

using namespace juce;
namespace {
constexpr int W=1040, H=458, bar=102, bottom=422, divider=789;
// The physical order of the controls is independent of host parameter order.
constexpr const char* dialIds[] {"input","gain","low","mid","hi","presence","resonance","output","on","off"};
constexpr int centers[] { 63, 155, 252, 345, 438, 531, 624, 726, 850, 970 };
constexpr int knobs=8, micOn=8, micOff=9;
const Colour paper(0xfff4ead5), accent(0xffff5951), muted(0xffbfb59f), coal(0xff13110f);
Font type(float h, float spacing=.05f, bool mono=false) {
    return Font(FontOptions(mono ? "Consolas" : "Arial",h,Font::bold).withKerningFactor(spacing));
}
void label(Graphics& g, String text, int x,int y,int w,int h, Colour c, float size,
           Justification where=Justification::centred, float tracking=.05f, bool mono=false) {
    g.setFont(type(size,tracking,mono)); g.setColour(c);
    g.drawText(text,x,y,w,h,where,false);
}
void gradient(Graphics& g, Colour a, Colour b, float start, float end) {
    g.setGradientFill(ColourGradient(a,0,start,b,0,end,false));
}
void groove(Graphics& g,int x,int y,int w) {
    g.setColour(Colours::black.withAlpha(.69f));g.fillRect(x,y,w,1);
    g.setColour(Colours::white.withAlpha(.09f));g.fillRect(x,y+1,w,1);
}
void screw(Graphics& g,float x,float y,float a) {
    g.setColour(Colour(0xff090909)); g.fillEllipse(x-7,y-7,14,15);
    gradient(g,Colour(0xff646765),Colour(0xff272928),y-6,y+5);
    g.fillEllipse(x-5.8f,y-5.8f,11.6f,11.6f);
    g.setColour(Colour(0xff121211)); g.drawLine(x-4*std::cos(a),y-4*std::sin(a),x+4*std::cos(a),y+4*std::sin(a),1.9f);
}
String readout(double v) {
    if (v<=-59.99) return "MUTE";
    return (v>.049 ? "+" : "") + String(std::abs(v)<.049 ? 0. : v,1) + " dB";
}
}

void Panel::Skin::drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,
                                   float from,float to,Slider& control) {
    const float cx=x+w*.5f, cy=y+h*.5f;
    const bool trim = control.getComponentID()=="input" || control.getComponentID()=="output";
    const bool gain=control.getComponentID()=="gain";
    const float radius=trim ? 29.f : (gain ? 33.f : 31.f), angle=from+pos*(to-from);
    auto point = [=](float a,float r) { return Point<float>(cx+std::sin(a)*r,cy-std::cos(a)*r); };
    auto disk = [&](float r,float dy=0) {g.fillEllipse(cx-r,cy-r+dy,2*r,2*r);};
    for (int i=0; i<=24; ++i) {
        const float a=from+(to-from)*i/24;
        g.setColour(i==12 ? paper : (i%3==0 ? Colour(0xffa69c89) : Colour(0xff706a61)));
        g.drawLine(Line<float>(point(a,radius+8),point(a,radius+(i%3==0 ? 13:10))),i%3==0 ? 1.7f : 1.f);
    }
    auto arc=[&](float a,float b,Colour colour) {
        Path p; p.addCentredArc(cx,cy,radius+4,radius+4,0,a,b,true);
        g.setColour(colour);g.strokePath(p,PathStrokeType(2.4f,PathStrokeType::curved,PathStrokeType::rounded));
    };
    arc(from,to,Colour(0xff0f1010));
    const auto mid=.5f*(from+to);
    if (std::abs(mid-angle)>.002f) arc(std::min(mid,angle),std::max(mid,angle),accent);
    for (int i=7;i>=0;--i) {
        g.setColour(Colours::black.withAlpha(.072f));
        disk(radius+i*.65f,4);
    }
    gradient(g,Colour(0xff777975),Colour(0xff101110),cy-radius,cy+radius);
    disk(radius+1);
    g.setColour(Colour(0xff111212)); disk(radius);
    for (int i=0;i<64;i++) {
        const float a=i*MathConstants<float>::twoPi/64;
        g.setColour(Colour(0xff434543).withAlpha(.62f+.27f*std::cos(a)));
        g.drawLine(Line<float>(point(a,radius-4.8f),point(a,radius-.6f)),1.15f);
    }
    gradient(g,Colour(0xff8a8b86),Colour(0xff262626),cy-radius,cy+radius);
    disk(radius-4.6f);
    if (gain) gradient(g,Colour(0xffa63a33),Colour(0xff391312),cy-radius,cy+radius);
    else gradient(g,Colour(trim ? 0xff484642 : 0xff55534d),Colour(0xff1a1918),cy-radius,cy+radius);
    disk(radius-5.9f);
    g.setColour(Colours::white.withAlpha(.034f));
    for (float r=4;r<radius-6;r+=2) g.drawEllipse(cx-r,cy-r,r*2,r*2,.55f);
    const auto pointer = Line<float>(point(angle,radius*.34f),point(angle,radius-1));
    g.setColour(coal);g.drawLine(pointer,5.6f);
    g.setColour(control.isMouseOverOrDragging()? Colours::white : (gain ? paper : accent));g.drawLine(pointer,3.55f);
    if (control.hasKeyboardFocus(false)) arc(from,to,paper);
}

void Panel::Skin::drawLinearSlider(Graphics& g,int x,int y,int w,int h,float pos,
        float,float,Slider::SliderStyle,Slider& control) {
    const float cx=x+w*.5f;
    const bool enabled=control.isEnabled();
    if (!enabled) g.beginTransparencyLayer(.22f);
    for (double d: {6.,0.,-6.,-12.,-18.,-24.,-36.,-48.,-60.}) {
        const float a = y+h*(1.f-float(control.valueToProportionOfLength(d)));
        float len = d==0 ? 24.f : (d==-6 || d==-18 || d==-48 ? 14.f : 19.f);
        g.setColour(d==0 ? accent : Colour(0xff686a65));
        g.drawLine(cx-len,a,cx-7,a,d==0 ? 1.7f : 1);
        g.drawLine(cx+7,a,cx+len,a,d==0 ? 1.7f : 1);
    }
    g.setColour(Colour(0xff4a4b46));g.fillRoundedRectangle(cx-4,y-4.f,8,h+9.f,4);
    g.setColour(Colour(0xff070807));g.fillRoundedRectangle(cx-4,y-5.f,8,h+9.f,4);
    g.setColour(accent.withAlpha(.78f));g.fillRoundedRectangle(cx-1.25f,pos,2.5f,y+h-pos+1,1);
    Rectangle<float> r(cx-20,pos-12,40,24);
    g.setColour(Colours::black.withAlpha(.45f)); g.fillRoundedRectangle(r.expanded(2).translated(0,3),4);
    g.setColour(Colour(0xff080908));g.fillRoundedRectangle(r.expanded(1),3);
    gradient(g,Colour(0xff90918a),Colour(0xff3c3e3b),r.getY(),pos-2);
    g.fillRoundedRectangle(r,2);
    gradient(g,Colour(0xff252624),Colour(0xff62635d),pos+1,r.getBottom());
    g.fillRect(cx-19,pos+1,38.f,10.f);
    g.setColour(coal);g.fillRect(cx-20,pos-3,40.f,6.f);
    g.setColour(paper);g.fillRect(cx-19,pos-1,38.f,2.f);
    if (!enabled) g.endTransparencyLayer();
}

void Panel::Skin::drawButtonBackground(Graphics& g,Button& b,const Colour&,bool over,bool down) {
    const auto bounds=b.getLocalBounds().toFloat().reduced(1);
    bool active=b.getToggleState() && b.getComponentID()!="cab" && b.getComponentID()!="diMatch";
    g.setColour(Colour(0xff080908));g.fillRoundedRectangle(bounds.expanded(1),4);
    Colour face=active ? Colour(0xffee4c44) : Colour(over ? 0xff504c46 : 0xff363431);
    if (down) face=face.darker(.25f);
    gradient(g,face.brighter(.11f),face.darker(active?.15f:.36f),0,bounds.getHeight());
    g.fillRoundedRectangle(bounds,3);
    g.setColour(Colours::white.withAlpha(.18f));g.drawHorizontalLine(1,4,bounds.getRight()-4);
    if (b.hasKeyboardFocus(false)) {g.setColour(paper);g.drawRoundedRectangle(bounds,3,1);}
}
void Panel::Skin::drawButtonText(Graphics& g,TextButton& b,bool,bool) {
    bool active=b.getToggleState();
    if (b.getComponentID()=="cab") {
        g.setColour(coal);
        g.fillRoundedRectangle(10.f,15.f,27.f,14.f,7.f);
        g.setColour(active ? accent : muted);
        g.fillEllipse(active ? 24.f:12.f,17.f,10.f,10.f);
        label(g,active ? "CAB ON":"CAB OFF",39,0,b.getWidth()-46,b.getHeight(),
              active ? paper : accent,14.f,Justification::centred,.025f);
    } else if (b.getComponentID()=="diMatch") {
        const int cy=b.getHeight()/2;
        g.setColour(coal);
        g.fillRoundedRectangle(10.f,cy-7.f,27.f,14.f,7.f);
        g.setColour(active ? accent : muted);
        g.fillEllipse(active ? 24.f:12.f,cy-5.f,10.f,10.f);
        g.setColour(active ? paper : muted);
        g.setFont(type(13.4f,.022f));
        g.drawFittedText("BLACKSTAR DI MATCH",42,0,b.getWidth()-80,b.getHeight(),
                         Justification::centred,1,.85f);
        label(g,active ? "ON":"OFF",b.getWidth()-38,0,33,b.getHeight(),
              active ? accent : muted,13.f,Justification::centred,.012f,true);
    } else if (b.getComponentID()=="reset") {
        g.setColour(muted);
        Path p; p.addCentredArc(22,21,6,6,0,-1.2f,4.4f,true);g.strokePath(p,PathStrokeType(1.7f));
        p.clear();p.addTriangle(14,20,15,13,20,19);g.fillPath(p);
        label(g,"SESSION",33,0,b.getWidth()-39,b.getHeight(),paper,14);
    } else {
        label(g,b.getButtonText(),0,0,b.getWidth(),b.getHeight(),active ? coal : paper,15,Justification::centred);
    }
}

Panel::Panel(RottingAmp& p) : AudioProcessorEditor(p), processor(p),
        surface(Image::RGB,W,H,true) {
    setLookAndFeel(&skin);
    setOpaque(true);
    Graphics bg(surface);
    background(bg);
    const char* models[] = {"EVH 5150","BLACKSTAR","BASS 5150"};
    for (int i=0; i<3; ++i) {
        auto& b = selectors[i];
        addAndMakeVisible(b); b.setButtonText(models[i]);
        b.onClick = [this,i] { processor.select(i); syncModel(); };
    }
    addAndMakeVisible(cabinetButton);
    cabinetButton.setComponentID("cab");
    cabinetButton.setButtonText("Cabinet");
    cabinetButton.setClickingTogglesState(true);
    cabinetButton.setTooltip("Switch the DL 212 and both SM57 paths on or off. Use OFF for an external IR.");
    cabinetLink=std::make_unique<RottingAmp::State::ButtonAttachment>(p.state,"cab",cabinetButton);
    cabinetButton.onClick=[this] { syncModel(); };
    addChildComponent(matchButton);
    matchButton.setComponentID("diMatch");
    matchButton.setButtonText("Blackstar DI Match");
    matchButton.setClickingTogglesState(true);
    matchButton.setTooltip("Use the DI from the Blackstar take with EVH 5150. Leave OFF for the original 5150 DI.");
    matchLink=std::make_unique<RottingAmp::State::ButtonAttachment>(p.state,"diMatch",matchButton);
    addAndMakeVisible(recallButton);
    recallButton.setComponentID("reset");
    recallButton.setButtonText("Session");
    recallButton.setTooltip("Restore session levels and tone, switch cabinet on, disable DI Match and keep the current amplifier.");
    recallButton.onClick=[this] {processor.recall(); syncModel();};
    const char* hints[] {"DI trim before the distortion stages","Distortion drive. 5.0 restores the session tone.",
        "Low shelf at 180 Hz",
        "Midrange at 720 Hz","High shelf at 2.35 kHz","Presence shelf at 4.6 kHz",
        "Resonance at 105 Hz","Final output level",
        "SM57 on axis. Pull down to mute.","SM57 at 55 degrees. Pull down to mute."};
    static_assert(std::size(dialIds)==std::size(centers) && std::size(hints)==std::size(dialIds));
    for (int i=0; i<int(std::size(dialIds)); ++i) {
        auto& d=dials[i]; addAndMakeVisible(d);
        d.setComponentID(dialIds[i]);
        d.setName(processor.state.getParameter(dialIds[i])->getName(64));
        d.setSliderStyle(i<knobs ? Slider::RotaryHorizontalVerticalDrag : Slider::LinearVertical);
        d.setRotaryParameters(MathConstants<float>::pi*1.24f,MathConstants<float>::pi*2.76f,true);
        d.setMouseDragSensitivity(i<knobs ? 177:230);
        d.setTextBoxStyle(Slider::NoTextBox,true,0,0);
        d.setTooltip(hints[i]);
        links[i]=std::make_unique<RottingAmp::State::SliderAttachment>(p.state,dialIds[i],d);
        d.onValueChange=[this,i] { repaint(centers[i]-46,i<knobs ? 296:372,92,34); };
    }
    setSize(W,H);
    syncModel();
    startTimerHz(30);
}
Panel::~Panel() {stopTimer();setLookAndFeel(nullptr);}
void Panel::resized() {
    for (int i=0;i<3;++i) selectors[i].setBounds(340+142*i,29,138,44);
    cabinetButton.setBounds(790,29,110,44);
    recallButton.setBounds(907,29,105,44);
    matchButton.setBounds(254,113,234,32);
    for (int i=0; i<knobs; ++i) dials[i].setBounds(centers[i]-46,194,92,98);
    for (int i=micOn; i<=micOff; ++i) dials[i].setBounds(centers[i]-43,173,86,195);
}
void Panel::syncModel() {
    if (active == processor.model() && cabinet == processor.cabinetEnabled()) return;
    active = processor.model();
    cabinet = processor.cabinetEnabled();
    for (int i=0; i<3; ++i) selectors[i].setToggleState(i==active,dontSendNotification);
    matchButton.setVisible(active==0);
    dials[micOn].setEnabled(cabinet);
    dials[micOff].setEnabled(cabinet && active!=2);
    dials[micOn].setVisible(cabinet);
    dials[micOff].setVisible(cabinet);
    dials[6].setName(active==1 ? "Depth":"Resonance");
    repaint();
}
void Panel::timerCallback() {
    syncModel();
    for (int i=0; i<2; ++i) {
        const auto v=Decibels::gainToDecibels(processor.peaks[i].exchange(0.f),-70.f);
        const float old=level[i];
        level[i]=std::max(v,old-1.6f);
        const int prev=hold[i];
        hold[i]=v>=0 ? 36 : std::max(0,hold[i]-1);
        if (old!=level[i] || (prev>0 && hold[i]==0)) repaint(30+375*i,353,358,56);
    }
}
void Panel::background(Graphics& g) {
    g.fillAll(Colour(0xff191715));
    gradient(g,Colour(0xff292623),Colour(0xff151412),0,bar);
    g.fillRect(0,0,W,bar);
    for (int j=0;j<bar;j+=6)
        for (int i=(j%12==0 ? 0:4);i<W;i+=8) {
            g.setColour(Colour(0xff313230));g.fillEllipse(i+.1f,j+.8f,4,4);
            g.setColour(Colour(0xff0d0e0e));g.fillEllipse(i+.1f,float(j),4,4);
        }
    gradient(g,Colour(0xff35332f),Colour(0xff22211f),bar,bottom);
    g.fillRect(0,bar,divider,bottom-bar);
    gradient(g,Colour(0xff25221f),Colour(0xff1d1b19),bar,bottom);
    g.fillRect(divider,bar,W-divider,bottom-bar);
    // Fine-grained powder coat is rendered only when the editor opens.
    Random rnd(186);
    for (int j=bar;j<bottom;++j)
        for (int i=0;i<W;++i) {
            bool bright=rnd.nextBool();
            g.setColour((bright ? Colours::white : Colours::black).withAlpha(rnd.nextFloat()*(bright ? .023f:.092f)));
            g.fillRect(i,j,1,1);
        }
    g.setColour(Colour(0xff0c0d0c));g.fillRect(0,bar-4,W,4);g.fillRect(divider,bar,2,bottom-bar);
    g.setColour(Colour(0xff50514b));g.fillRect(0,bar,W,1);g.fillRect(divider-1,bar,1,bottom-bar);
    groove(g,0,bottom,W);
    for (int x=353; x<695; x+=19) {
        g.setColour(Colour(0xff343533));g.fillRoundedRectangle(x,435.f,13.f,11.f,3);
        g.setColour(Colour(0xff090a0a));g.fillRoundedRectangle(x,434.f,13.f,11.f,3);
    }
   #ifdef ROT_HAS_BANNER
    // Use the original studio artwork only in the header. The attachment is
    // embedded in this build, so the DAW never needs the external PNG.
    {
        Graphics::ScopedSaveState save(g);
        constexpr int logoRight=108;
        g.reduceClipRegion(0,0,logoRight,bar-4);
        g.setImageResamplingQuality(Graphics::highResamplingQuality);
        auto art=ImageCache::getFromMemory(StudioArt::Studio_png,StudioArt::Studio_pngSize);
        g.drawImage(art,Rectangle<float>(-33.f,-3.f,190.f,107.f));
        ColourGradient shade(Colour(0xff151310),0,0,Colour(0xff191715),logoRight,0,false);
        shade.addColour(.21,Colour(0x99151310));
        shade.addColour(.33,Colours::transparentBlack);
        shade.addColour(.80,Colours::transparentBlack);
        shade.addColour(.94,Colour(0xeb191715));
        g.setGradientFill(shade);
        g.fillRect(0,0,logoRight,bar-4);
    }
   #else
    // Reproducible unbranded build when no local artwork was supplied.
    Path badge;
    badge.startNewSubPath(44,30);badge.lineTo(72,30);badge.lineTo(65,41);badge.lineTo(51,41);
    badge.lineTo(59,50);badge.lineTo(51,62);badge.lineTo(36,43);badge.closeSubPath();
    badge.startNewSubPath(75,34);badge.lineTo(84,45);badge.lineTo(67,72);badge.lineTo(43,72);
    badge.lineTo(51,61);badge.lineTo(61,61);badge.closeSubPath();
    g.setColour(accent);g.fillPath(badge);
   #endif
    {
        Graphics::ScopedSaveState save(g);
        g.addTransform(AffineTransform::shear(-.13f,0));
        g.setFont(Font(FontOptions("Impact",43,Font::plain).withKerningFactor(.02f)));
        g.setColour(paper);g.drawText("ROTTING",111,21,138,48,Justification::centredLeft,false);
        g.setColour(accent);g.drawText("AMP",247,21,78,48,Justification::centredLeft,false);
    }
    label(g,"ROTTING PIT STUDIO",103,65,219,16,muted,12,Justification::centredLeft,.29f);
    g.setColour(Colour(0xff0b0c0c));g.fillRoundedRectangle(334.f,23.f,434.f,56.f,6);
    g.setColour(Colour(0xff454644));g.drawRoundedRectangle(334.f,23.f,434.f,56.f,6,1);
    groove(g,43,154,704);groove(g,43,340,704);
    label(g,"METAL MUFF   /   CLEAN CHANNEL",335,113,407,33,muted,13.4f,Justification::centredRight,.09f);
    for (int x : {204,675}) {
        g.setColour(Colour(0xff151615));g.fillRect(x,178,1,142);
        g.setColour(Colour(0xff454744));g.fillRect(x+1,178,1,142);
    }
    for (int i=0;i<2;++i) for (int j=0;j<2;++j)
        screw(g, i==0 ? 16.f : W-16.f,j==0 ? 16.f : H-17.f,.75f+1.2f*i+.6f*j);
}

void Panel::meter(Graphics& g,int which,int x) {
    label(g,which?"OUT":"IN",x,369,38,19,muted,13,Justification::centredLeft);
    g.setColour(Colour(0xff101210));g.fillRoundedRectangle(x+41.f,370.f,246.f,16.f,3);
    for (int j=0; j<=32; ++j) {
        float db = -48.f+1.5f*j;
        const int px = x+45+roundToInt(j*7.25f);
        bool lit = level[which] >= db || (hold[which]>0 && j==32);
        auto colour=j<25 ? Colour(0xffc7dba4) : (j<31 ? Colour(0xffffb252):Colour(0xfffe5436));
        g.setColour(lit ? colour : Colour(0xff333531));
        g.fillRect(px,373,6,10);
        if (j==0 || j==12 || j==20 || j==24 || j==28 || j==32)
            label(g,String(roundToInt(db)),px-14,350,34,17,muted,11.8f,Justification::centred,0,true);
    }
    String str = level[which]<-60 ? "--" : String(level[which],1);
    label(g,str,x+289,369,47,19,hold[which] ? accent:paper,15,Justification::centredRight,.01f,true);
}

void Panel::directPanel(Graphics& g) {
    const int left=divider+1, width=W-left;
    label(g,"PRE-CAB OUT",left,112,width,33,paper,15.2f,Justification::centred,.12f);
    groove(g,811,144,207);
    // Panel jack represents the signal sent to the next insert in the host.
    constexpr float cx=915, cy=232;
    auto disc=[&](float r) {g.fillEllipse(cx-r,cy-r,2*r,2*r);};
    g.setColour(Colours::black.withAlpha(.42f));
    g.fillEllipse(cx-54,cy-48,108,108);
    gradient(g,Colour(0xff61645f),coal,cy-53,cy+53); disc(53);
    g.setColour(Colour(0xff101111)); disc(51);
    g.setColour(accent);g.drawEllipse(cx-47,cy-47,94,94,2);
    Path nut;
    nut.addPolygon({cx,cy},6,41.f,MathConstants<float>::pi/6);
    gradient(g,Colour(0xffdbdbcf),Colour(0xff4b4c49),cy-35,cy+35);
    g.fillPath(nut);
    gradient(g,Colour(0xff393a38),Colour(0xffeeecde),cy-30,cy+30); disc(31);
    g.setColour(coal);disc(27);
    gradient(g,Colour(0xffc7c7bd),Colour(0xff525450),cy-26,cy+26);disc(24);
    gradient(g,Colour(0xff090a0a),Colour(0xff4a4b46),cy-20,cy+20);disc(19);
    g.setColour(Colour(0xff080909));disc(16);
    label(g,"CAB OFF",left,300,width,29,accent,21,Justification::centred,.12f);
    label(g,"Insert your IR loader",left,343,width,20,paper,15,Justification::centred,.015f);
    label(g,"after RottingAmp",left,363,width,20,paper,15,Justification::centred,.015f);
    label(g,"MIC MIX BYPASSED",left,425,width,30,muted,12.5f,Justification::centred,.12f);
}

void Panel::paint(Graphics& g) {
    g.drawImageAt(surface,0,0);
    const char* names[] = {"EVH 5150 CLASSIC","BLACKSTAR","5150 BASS"};
    g.setColour(accent);g.fillRect(44,123,4,14);
    label(g,names[jmax(0,active)],58,112,276,36,paper,19,Justification::centredLeft,.08f);
    const char* titles[] = {"INPUT","GAIN","LOW","MID","HI","PRESENCE",active==1?"DEPTH":"RESONANCE","OUTPUT"};
    for (int i=0; i<knobs; ++i) {
        int cx=centers[i];
        const bool gain=i==1;
        label(g,titles[i],cx-46,166,92,24,gain ? accent : paper,14.f);
        const double v=dials[i].getValue();
        label(g,gain ? String(v,1) : readout(v),cx-46,298,92,24,
              gain ? accent : (std::abs(v)<.05 ? muted:accent),15,Justification::centred,.012f,true);
    }
    meter(g,0,42);meter(g,1,415);
    label(g,cabinet ? "DL 212    /    G75":"DIRECT   /   NO CAB",44,425,285,30,
          muted,13,Justification::centredLeft,.15f);
    if (!cabinet) { directPanel(g); return; }
    const bool bass=active==2;
    label(g,bass?"SINGLE SM57":"FREDMAN   /   SM57",divider+2,112,W-divider-5,33,paper,15.2f);
    groove(g,811,144,207);
    label(g,String::fromUTF8("ON   0°"),807,148,86,22,accent,14.8f);
    label(g,bass?"OFF":String::fromUTF8("OFF   55°"),927,148,86,22,bass?Colour(0xff62635f):paper,14.8f);
    for (auto v: {6,0,-12,-24,-60}) {
        int y=185+roundToInt(171*(1.-dials[micOn].valueToProportionOfLength(v)));
        label(g,v==-60 ? "MUTE" : (v>0 ? "+6":String(v)),884,y-8,52,16,v==0 ? accent:muted,12,Justification::centred,0,true);
    }
    for (int i=micOn;i<=micOff;++i) {
        g.setColour(coal);g.fillRoundedRectangle(centers[i]-43.f,374.f,86,26,3);
        label(g,dials[i].isEnabled()?readout(dials[i].getValue()):"--",centers[i]-43,374,86,26,paper,15,Justification::centred,.012f,true);
    }
    label(g,bass ? "CONE  /  DUST CAP" : "MICROPHONE MIX",divider+1,425,W-divider-3,30,muted,12.5f,Justification::centred,.12f);
}
