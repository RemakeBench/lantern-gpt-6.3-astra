// The workshop alphabet. All paths are drawn by hand on a 100-unit cap grid.
// The pen language uses M for a new stroke, pairs for endpoints, Q for
// quadratic shoulders, C for cubic curves and Z for a loop. Width is the
// distance between extreme pen centres. Numerals have a common advance.
namespace {
struct Glyph {int width;const char* path;};
Glyph alphabet(unsigned c){
    switch(c){
    case ' ':return {36,""};
    case 'A':return {69,"M0 0 31 100 38 100 69 0 M11 32 58 32"};
    case 'B':return {63,"M0 0 0 100 39 100 Q60 100 60 80 60 73 Q60 53 39 53 0 53 M39 53 Q63 53 63 32 63 21 Q63 0 40 0 0 0"};
    case 'C':return {61,"M61 78 Q60 100 37 100 25 100 Q0 100 0 74 0 26 Q0 0 25 0 38 0 Q60 0 61 22"};
    case 'D':return {65,"M0 0 0 100 32 100 Q65 100 65 66 65 34 Q65 0 32 0 Z"};
    case 'E':return {56,"M56 100 0 100 0 0 56 0 M0 52 47 52"};
    case 'F':return {55,"M55 100 0 100 0 0 M0 53 45 53"};
    case 'G':return {65,"M63 79 Q61 100 40 100 26 100 Q0 100 0 74 0 26 Q0 0 26 0 40 0 Q65 0 65 25 65 46 38 46"};
    case 'H':return {63,"M0 0 0 100 M63 100 63 0 M0 52 63 52"};
    case 'I':return {28,"M0 100 28 100 M14 100 14 0 M0 0 28 0"};
    case 'J':return {52,"M52 100 52 24 Q52 0 29 0 21 0 Q0 0 0 21"};
    case 'K':return {63,"M0 0 0 100 M62 100 0 34 M26 61 63 0"};
    case 'L':return {54,"M0 100 0 0 54 0"};
    case 'M':return {80,"M0 0 0 100 4 100 40 27 76 100 80 100 80 0"};
    case 'N':return {66,"M0 0 0 100 3 100 63 0 66 0 66 100"};
    case 'O':return {66,"M27 100 39 100 Q66 100 66 72 66 28 Q66 0 39 0 27 0 Q0 0 0 28 0 72 Q0 100 27 100 Z"};
    case 'P':return {60,"M0 0 0 100 38 100 Q60 100 60 79 60 67 Q60 45 38 45 0 45"};
    case 'Q':return {68,"M27 100 39 100 Q66 100 66 72 66 28 Q66 0 39 0 27 0 Q0 0 0 28 0 72 Q0 100 27 100 Z M41 25 68 -4"};
    case 'R':return {62,"M0 0 0 100 37 100 Q60 100 60 79 60 70 Q60 48 37 48 0 48 M33 48 62 0"};
    case 'S':return {61,"M59 80 Q58 100 37 100 23 100 Q1 100 1 80 1 74 Q1 59 20 55 43 49 Q61 45 61 27 61 21 Q61 0 37 0 24 0 Q1 0 0 22"};
    case 'T':return {66,"M0 100 66 100 M33 100 33 0"};
    case 'U':return {63,"M0 100 0 25 Q0 0 25 0 38 0 Q63 0 63 25 63 100"};
    case 'V':return {68,"M0 100 31 0 37 0 68 100"};
    case 'W':return {91,"M0 100 18 0 22 0 45 78 46 78 69 0 73 0 91 100"};
    case 'X':return {62,"M0 100 62 0 M0 0 62 100"};
    case 'Y':return {66,"M0 100 33 49 66 100 M33 49 33 0"};
    case 'Z':return {60,"M0 100 60 100 60 96 0 4 0 0 60 0"};

    case '0':return {57,"M24 100 33 100 Q57 100 57 75 57 25 Q57 0 33 0 24 0 Q0 0 0 25 0 75 Q0 100 24 100 Z M1 19 56 81"};
    case '1':return {57,"M6 77 31 100 31 0 M7 0 55 0"};
    case '2':return {57,"M0 77 Q0 100 24 100 33 100 Q57 100 57 78 57 73 Q57 62 44 50 9 18 Q0 10 0 0 57 0"};
    case '3':return {57,"M1 81 Q2 100 23 100 33 100 Q55 100 55 80 55 73 Q55 52 34 52 19 52 M34 52 Q57 52 57 31 57 22 Q57 0 34 0 23 0 Q1 0 0 21"};
    case '4':return {57,"M44 0 44 100 39 100 0 35 0 29 57 29"};
    case '5':return {57,"M54 100 5 100 2 55 5 55 Q10 61 22 61 34 61 Q57 61 57 38 57 23 Q57 0 34 0 23 0 Q1 0 0 21"};
    case '6':return {57,"M55 83 Q53 100 34 100 25 100 Q0 100 0 71 0 24 Q0 0 23 0 34 0 Q57 0 57 24 57 35 Q57 57 34 57 24 57 Q0 57 0 35"};
    case '7':return {57,"M0 100 57 100 57 94 20 0"};
    case '8':return {57,"M24 52 Q2 52 2 73 2 80 Q2 100 24 100 33 100 Q55 100 55 80 55 73 Q55 52 33 52 24 52 Q0 52 0 30 0 22 Q0 0 24 0 33 0 Q57 0 57 22 57 30 Q57 52 33 52"};
    case '9':return {57,"M2 17 Q4 0 23 0 32 0 Q57 0 57 29 57 76 Q57 100 34 100 23 100 Q0 100 0 76 0 65 Q0 43 23 43 33 43 Q57 43 57 65"};

    case 'a':return {50,"M3 55 Q4 71 22 71 29 71 Q50 71 50 51 50 0 M50 37 21 37 Q0 37 0 19 Q0 0 19 0 28 0 Q43 0 50 13"};
    case 'b':return {51,"M0 100 0 0 M0 53 Q4 71 23 71 28 71 Q51 71 51 47 51 24 Q51 0 28 0 23 0 Q4 0 0 17"};
    case 'c':return {47,"M47 54 Q44 71 28 71 22 71 Q0 71 0 48 0 23 Q0 0 22 0 28 0 Q45 0 47 17"};
    case 'd':return {51,"M51 100 51 0 M51 54 Q47 71 28 71 23 71 Q0 71 0 47 0 24 Q0 0 23 0 28 0 Q47 0 51 17"};
    case 'e':return {51,"M0 34 51 34 51 48 Q51 71 28 71 23 71 Q0 71 0 48 0 23 Q0 0 23 0 30 0 Q47 0 50 14"};
    case 'f':return {33,"M33 100 25 100 Q10 100 10 85 10 0 M0 68 32 68"};
    case 'g':return {51,"M51 71 51 -6 Q51 -29 28 -29 22 -29 Q5 -29 3 -15 M51 54 Q47 71 28 71 23 71 Q0 71 0 47 0 26 Q0 3 23 3 28 3 Q47 3 51 20"};
    case 'h':return {50,"M0 100 0 0 M0 50 Q6 71 25 71 29 71 Q50 71 50 49 50 0"};
    case 'i':return {0,"M0 70 0 0 M0 99 0 100"};
    case 'j':return {19,"M19 70 19 -11 Q19 -29 0 -29 M19 99 19 100"};
    case 'k':return {49,"M0 100 0 0 M46 71 0 28 M20 46 49 0"};
    case 'l':return {12,"M0 100 0 14 Q0 0 12 0"};
    case 'm':return {82,"M0 71 0 0 M0 51 Q6 71 21 71 23 71 Q41 71 41 50 41 0 M41 51 Q47 71 62 71 64 71 Q82 71 82 50 82 0"};
    case 'n':return {50,"M0 71 0 0 M0 50 Q6 71 25 71 29 71 Q50 71 50 49 50 0"};
    case 'o':return {51,"M23 71 28 71 Q51 71 51 47 51 24 Q51 0 28 0 23 0 Q0 0 0 24 0 47 Q0 71 23 71 Z"};
    case 'p':return {51,"M0 71 0 -29 M0 53 Q4 71 23 71 28 71 Q51 71 51 47 51 24 Q51 0 28 0 23 0 Q4 0 0 17"};
    case 'q':return {51,"M51 71 51 -29 M51 54 Q47 71 28 71 23 71 Q0 71 0 47 0 24 Q0 0 23 0 28 0 Q47 0 51 17"};
    case 'r':return {34,"M0 71 0 0 M0 47 Q6 71 27 71 34 71"};
    case 's':return {46,"M45 56 Q43 71 26 71 19 71 Q1 71 1 55 Q1 42 14 39 32 35 Q46 32 46 18 Q46 0 27 0 19 0 Q2 0 0 16"};
    case 't':return {33,"M11 93 11 16 Q11 0 27 0 33 0 M0 69 33 69"};
    case 'u':return {50,"M0 71 0 21 Q0 0 21 0 25 0 Q44 0 50 21 M50 71 50 0"};
    case 'v':return {52,"M0 71 24 0 28 0 52 71"};
    case 'w':return {77,"M0 71 16 0 20 0 38 56 39 56 57 0 61 0 77 71"};
    case 'x':return {48,"M0 71 48 0 M0 0 48 71"};
    case 'y':return {51,"M0 71 25 0 M51 71 20 -14 Q15 -29 0 -29"};
    case 'z':return {47,"M0 71 47 71 47 68 0 3 0 0 47 0"};

    case '-':return {38,"M0 45 38 45"};
    case 0x2013:case 0x2014:return {72,"M0 45 72 45"};
    case '+':return {52,"M0 45 52 45 M26 71 26 19"};
    case '=':return {52,"M0 59 52 59 M0 31 52 31"};
    case '*':return {44,"M22 100 22 54 M0 89 44 65 M0 65 44 89"};
    case 0xd7:return {48,"M0 21 48 69 M48 21 0 69"};
    case '/':return {46,"M0 -4 46 104"};
    case 92:return {46,"M46 -4 0 104"};
    case '|':return {0,"M0 -5 0 105"};
    case '!':return {0,"M0 100 0 26 M0 1 0 0"};
    case '?':return {53,"M0 80 Q1 100 23 100 32 100 Q53 100 53 80 53 74 Q53 63 37 52 Q26 44 26 32 26 25 M26 1 26 0"};
    case '.':return {0,"M0 0 0 2"};
    case ',':return {9,"M9 3 9 -6 0 -19"};
    case ':':return {0,"M0 70 0 68 M0 2 0 0"};
    case ';':return {9,"M9 70 9 68 M9 3 9 -6 0 -19"};
    case 0xb7:case 0x2022:return {0,"M0 48 0 50"};
    case 0xb0:return {29,"M14 100 Q29 100 29 84 Q29 69 14 69 Q0 69 0 84 Q0 100 14 100 Z"};
    case 39:return {3,"M3 100 0 82"};
    case 34:return {24,"M3 100 0 82 M24 100 21 82"};
    case '(':return {25,"M25 106 Q0 88 0 46 Q0 4 25 -14"};
    case ')':return {25,"M0 106 Q25 88 25 46 Q25 4 0 -14"};
    case '[':return {23,"M23 104 0 104 0 -12 23 -12"};
    case ']':return {23,"M0 104 23 104 23 -12 0 -12"};
    case '<':return {44,"M44 81 0 48 44 15"};
    case '>':return {44,"M0 81 44 48 0 15"};
    case '%':return {74,"M4 0 70 100 M13 100 Q26 100 26 86 26 76 Q26 62 13 62 Q0 62 0 76 0 86 Q0 100 13 100 Z M61 38 Q74 38 74 24 74 14 Q74 0 61 0 Q48 0 48 14 48 24 Q48 38 61 38 Z"};
    case '#':return {68,"M28 100 11 0 M58 100 41 0 M5 67 68 67 M0 33 63 33"};
    case '&':return {68,"M68 0 15 60 Q6 70 6 81 Q6 100 25 100 Q43 100 43 84 Q43 71 29 62 13 50 Q0 41 0 26 Q0 0 26 0 Q55 0 65 40"};
    case '_':return {54,"M0 -8 54 -8"};
    case '^':return {48,"M0 69 24 100 48 69"};
    case '~':return {58,"M0 44 Q9 61 29 47 Q49 33 58 50"};
    case '@':return {88,"M68 5 Q56 0 42 0 Q0 0 0 50 Q0 100 46 100 Q88 100 88 57 Q88 25 71 25 Q60 25 60 39 60 68 M60 56 Q57 71 45 71 Q26 71 26 46 Q26 25 41 25 Q54 25 60 41"};
    case '$':return {58,"M56 79 Q55 93 33 93 22 93 Q0 93 0 73 Q0 57 20 52 38 48 Q58 43 58 27 Q58 7 36 7 25 7 Q3 7 2 21 M29 105 29 -5"};
    case '{':return {27,"M27 105 Q10 105 10 87 10 60 Q10 47 0 47 Q10 47 10 34 10 7 Q10 -10 27 -10"};
    case '}':return {27,"M0 105 Q17 105 17 87 17 60 Q17 47 27 47 Q17 47 17 34 17 7 Q17 -10 0 -10"};
    case 96:return {13,"M0 100 13 84"};
    case 0x2190:return {85,"M85 50 0 50 M33 82 0 50 33 18"};
    case 0x2191:return {64,"M32 0 32 91 M0 58 32 91 64 58"};
    case 0x2192:return {85,"M0 50 85 50 M52 82 85 50 52 18"};
    case 0x2193:return {64,"M32 91 32 0 M0 33 32 0 64 33"};
    default:return alphabet('?');
    }
}

using PenPath=std::vector<XY>;
using PenDrawing=std::vector<PenPath>;
bool same(XY a,XY b){return inner(a-b,a-b)<1e-13f;}
struct LetterStyle {float tracking,stroke,width;bool stencil;};
float inkScale(LetterStyle s){return .01f*s.width*(1-.4f*s.stroke);}
float glyphAdvance(unsigned c,LetterStyle style){
    auto g=alphabet(c);
    return c==' '?g.width*.01f*style.width:g.width*inkScale(style)+style.stroke;
}
float kerning(unsigned a,unsigned b,float tracking){
    if(!a||!b)return 0;
    // Open diagonal pairs can nest a little. Keep digits on a fixed grid.
    float k=0;
    if((a=='A'&&(b=='V'||b=='W'||b=='T'||b=='Y'))||
       (b=='A'&&(a=='V'||a=='W'||a=='T'||a=='Y'))||
       (a=='L'&&(b=='T'||b=='Y'||b=='V')))k=.109f;
    else if((a=='T'||a=='F')&&b>='a'&&b<='z')k=.079f;
    else if((a=='A'&&(b=='O'||b=='C'))||(b=='A'&&a=='O'))k=.04f;
    return tracking-std::min(k,.8f*std::max(0.f,tracking));
}
unsigned nextChar(std::string_view& str){
    unsigned c=static_cast<unsigned char>(str.front());str.remove_prefix(1);
    if(c<128)return c;
    int n=c<0xe0?1:c<0xf0?2:3;
    c&=0x7fu>>(n+1);
    while(n--){
        if(str.empty()||(str.front()&0xc0)!=0x80)return '?';
        c=(c<<6)|(str.front()&0x3f);
        str.remove_prefix(1);
    }
    return c;
}
template<class Draw>float runText(std::string_view str,LetterStyle s,Draw draw){
    unsigned prev=0;float x=0;
    while(!str.empty()){
        unsigned c=nextChar(str);
        x+=kerning(prev,c,s.tracking);
        if(c!=' ')draw(x,c);
        x+=glyphAdvance(c,s);
        prev=c;
    }
    return x;
}
template<class Draw>void layout(std::string_view text,LetterStyle s,int align,Draw draw){
    float y=0;
    while(!text.empty()){
        auto end=text.find('\n');
        auto line=text.substr(0,end);
        float advance=runText(line,s,[](float,unsigned){});
        float shift=align<0?0.f:align>0?-advance:-advance*.5f;
        runText(line,s,[&](float x,unsigned c){draw(x+shift,y,c);});
        y-=1.48f;
        if(end==std::string_view::npos)break;
        text.remove_prefix(end+1);
    }
}

// Break a real painted bridge across the counters of a stencil. This is a
// cut in the pen path, not a second colored strip over the top of a letter.
PenDrawing splitBridge(const PenDrawing& paths,float center,float gap,bool vertical){
    PenDrawing out;
    for(auto& path:paths){
        for(float sign:{-1.f,1.f}){
            auto dist=[&](XY p){return sign*((vertical?p.x:p.y)-center)-gap*.5f;};
            PenPath stroke;
            auto flush=[&](){if(stroke.size()>=2)out.push_back(std::move(stroke));stroke.clear();};
            XY last=path.front();float a=dist(last);
            if(a>=0)stroke.push_back(last);
            for(size_t i=1;i<path.size();i++){
                XY cur=path[i];float b=dist(cur);
                if((a>=0)!=(b>=0)){
                    XY q=last+(cur-last)*(a/(a-b));
                    if(stroke.empty()||!same(q,stroke.back()))stroke.push_back(q);
                    if(b<0)flush();
                }
                if(b>=0&&(stroke.empty()||!same(cur,stroke.back())))stroke.push_back(cur);
                last=cur;a=b;
            }
            flush();
        }
    }
    return out;
}
PenDrawing pen(unsigned ch,LetterStyle style){
    Glyph glyph=alphabet(ch);
    const char* it=glyph.path;
    PenDrawing result;
    auto skip=[&]{while(*it==' ')it++;};
    auto number=[&]{
        skip();int s=1,value=0;
        if(*it=='-'){it++;s=-1;}
        while(*it>='0'&&*it<='9')value=value*10+(*it++-'0');
        return s*value;
    };
    auto pair=[&](){
        float x=number()*inkScale(style)+style.stroke*.5f;
        float y=(number()*.01f-.5f)*(1-style.stroke);
        return XY{x,y};
    };
    while(*it){
        skip();if(!*it)break;
        if(*it=='M'){it++;result.push_back({pair()});continue;}
        auto& path=result.back();
        auto line=[&](XY p){if(!same(p,path.back()))path.push_back(p);};
        if(*it=='Z'){++it;line(path.front());continue;}
        if(*it=='Q'){
            ++it;
            auto a=path.back(),b=pair(),c=pair();
            auto q=a-b*2.f+c;
            int n=std::clamp(int(std::ceil(11.f*std::sqrt(std::sqrt(inner(q,q))))),3,14);
            for(int i=1;i<=n;i++){
                float t=float(i)/n,u=1-t;
                line(a*(u*u)+b*(2*u*t)+c*(t*t));
            }
            continue;
        }
        if(*it=='C'){
            ++it;auto a=path.back(),b=pair(),c=pair(),d=pair();
            for(int i=1;i<=12;i++){
                float t=float(i)/12,u=1-t;
                line(a*(u*u*u)+b*(3*u*u*t)+c*(3*t*t*u)+d*(t*t*t));
            }
            continue;
        }
        if((*it>='0'&&*it<='9')||*it=='-')line(pair());
        else ++it;
    }
    if(style.stencil){
        bool enclosed=std::string_view("ABDOPQR04689abdegopq").find(char(ch))!=std::string_view::npos;
        if(enclosed){
            bool vertical=ch!='A'&&ch!='4';
            float mid=vertical?glyphAdvance(ch,style)*.51f:.132f;
            return splitBridge(result,mid,style.stroke+.068f,vertical);
        }
    }
    return result;
}

// A narrow, solid extrusion of a planar pen stroke. Separate returns on both
// sides, a small sloping ink shoulder and round tips remain visible at grazing
// incidence. Curves transport the pen's lateral frame continuously.
void roundTip(Shape& m,XY p,XY dir,float r){
    XY u=cw(dir);
    constexpr int n=6;
    XY last=u;
    for(int j=1;j<=n;j++){
        float a=pi*j/n;
        XY next=j==n?u*(-1.f):u*std::cos(a)+dir*std::sin(a);
        V a0=xyz(p+last*r),a1=xyz(p+next*r);
        V b0=a0+Z*.79f,b1=a1+Z*.79f;
        V c0=xyz(p+last*(.939f*r),1),c1=xyz(p+next*(.939f*r),1);
        m.quad(a0,a1,b1,b0);
        m.quad(b0,b1,c1,c0,-1,.48f);
        m.addFace(c0,c1,xyz(p,1));
        m.addFace(a1,a0,xyz(p));
        last=next;
    }
}
void lineBody(Shape& m,const PenPath& p,float r){
    int n=int(p.size());if(n<2)return;
    bool loop=n>3&&same(p.front(),p.back());
    std::vector<XY> d;
    for(int i=0;i<n-1;i++)d.push_back(unit2(p[i+1]-p[i]));
    auto join=[&](int i){
        if(!loop&&(i==0||i==n-1))return false;
        XY a=d[ringIndex(i-1,n-1)],b=d[ringIndex(i,n-1)];
        if(inner(a,b)<.595f)return false;
        float l0=std::sqrt(inner(p[ringIndex(i-1,n-1)]-p[i],p[ringIndex(i-1,n-1)]-p[i]));
        float l1=std::sqrt(inner(p[ringIndex(i+1,n-1)]-p[i],p[ringIndex(i+1,n-1)]-p[i]));
        return r*std::abs(side(a,b))/(1+inner(a,b))<.459f*std::min(l0,l1);
    };
    auto offset=[&](int i,XY tangent){
        if(!join(i))return cw(tangent)*r;
        auto a=d[ringIndex(i-1,n-1)],b=d[ringIndex(i,n-1)];
        return cw(a+b)*(r/(1+inner(a,b)));
    };
    for(int j=0;j<n-1;j++){
        XY a=p[j],b=p[j+1],u=offset(j,d[j]),v=offset(j+1,d[j]);
        auto a0=xyz(a+u),a1=xyz(a-u),b0=xyz(b+v),b1=xyz(b-v);
        auto c0=xyz(a+u*.939f,1),c1=xyz(a-u*.939f,1);
        auto e0=xyz(b+v*.939f,1),e1=xyz(b-v*.939f,1);
        V rise=Z*.79f;
        m.quad(c1,c0,e0,e1);
        m.quad(a1,b1,b0,a0);
        m.quad(a0,b0,b0+rise,a0+rise);
        m.quad(b1,a1,a1+rise,b1+rise);
        m.quad(a0+rise,b0+rise,e0,c0,-1,.48f);
        m.quad(b1+rise,a1+rise,c1,e1,-1,.48f);
        if(!join(j))roundTip(m,a,d[j]*-1.f,r);
        if(!join(j+1))roundTip(m,b,d[j],r);
    }
}
Shape glyphBody(unsigned c,LetterStyle s){
    Shape m;
    for(auto& path:pen(c,s))lineBody(m,path,s.stroke*.5f);
    return m;
}
} // anonymous

float textWidth(std::string_view str,float h,float tracking,float stroke,float widthScale){
    LetterStyle style{tracking,stroke,widthScale,false};
    float longest=0;
    while(!str.empty()){
        size_t end=str.find('\n');
        longest=std::max(longest,runText(str.substr(0,end),style,[](float,unsigned){}));
        if(end==std::string_view::npos)break;
        str.remove_prefix(end+1);
    }
    return longest*h;
}
std::vector<Stroke> lettering(std::string_view str,float h,float tracking,float stroke,
                              float widthScale,int align,bool stencil){
    std::vector<Stroke> ink;
    LetterStyle style{tracking,stroke,widthScale,stencil};
    layout(str,style,align,[&](float x,float y,unsigned c){
        for(auto& path:pen(c,style))for(size_t i=1;i<path.size();i++){
            XY a=path[i-1]+XY{x,y},b=path[i]+XY{x,y};
            ink.push_back({a.x*h,a.y*h,b.x*h,b.y*h,h*stroke*.5f});
        }
    });
    return ink;
}
void Kit::text(V p,std::string_view str,float h,int m,float tracking,float stroke,
               float widthScale,int align,float depth,bool stencil){
    if(h<=0||stroke<=0||widthScale<=0||str.empty())return;
    LetterStyle style{tracking,stroke,widthScale,stencil};
    float d=std::max(.001f,depth);
    layout(str,style,align,[&](float x,float y,unsigned c){
        int id=cached(key(12,{float(c),stroke,widthScale,float(stencil)}),
                      [=]{return glyphBody(c,style);});
        put(id,tr(p+V{x*h,y*h,0})*scale(h,h,d*h),m);
    });
}
