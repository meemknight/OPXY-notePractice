#include "display.h"
#include "game.hpp"
#include <opxy/track_control/TrackControl.hpp>
namespace notepractice {
inline void display_reset(DisplayState& s) {s.header.reset();}
inline unsigned word_value(opxy::i32 word) { return word<0 ? 0u : static_cast<unsigned>(word)>>16; }
inline void number(char* out, unsigned value) {
 unsigned i=0;
 if(value>=100) out[i++]=static_cast<char>('0'+value/100%10);
 if(value>=10) out[i++]=static_cast<char>('0'+value/10%10);
 out[i++]=static_cast<char>('0'+value%10); out[i]=0;
}
inline void note_name(char* out, unsigned pitch) {
 static const char* const names[12]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
 const char* name=names[pitch%12]; unsigned i=0;
 while(*name) out[i++]=*name++;
 out[i++]=static_cast<char>('0'+pitch/12-1); out[i]=0;
}
inline int pitch_y(unsigned n, bool flat=false, bool bass=false) {
 static const int sharp_degree[12]={0,0,1,1,2,3,3,4,4,5,5,6};
 static const int flat_degree[12]={0,1,1,2,2,3,4,4,5,5,6,6};
 return 165-((static_cast<int>(n/12)-(bass?3:5))*7+(flat?flat_degree[n%12]:sharp_degree[n%12])-(bass?4:2))*6;
}
inline int staff_y(unsigned n, unsigned mode, unsigned signature, bool bass=false) {
 // The sixth sharp in F-sharp major is E-sharp, sounding as F.
 if(mode==4 && signature==6 && n%12==5) return pitch_y(n-1,false,bass);
 return pitch_y(n,mode==4 && signature_count(signature)<0,bass);
}
inline void ledgers(Frame& f, unsigned first, int x, int y) {
 using namespace opxy::draw;
 for(unsigned i=0;i<4;++i) {
   const int line=y<117 ? 117-12*static_cast<int>(i+1) : 165+12*static_cast<int>(i+1);
   if((y<117 && y<=line) || (y>165 && y>=line)) place(f,first+i,x*unit,line*unit,unit,0,opxy::draw::Paint::keep);
   else hide(f,first+i);
 }
}
inline void length_glyph(Frame& f, unsigned i, unsigned base, int x, int y, unsigned length, unsigned shade) {
 using namespace opxy::draw;
 if(length==1 || length==2) {
   hide(f,base);
   place(f,168+i,x*unit,y*unit,unit,shade,opxy::draw::Paint::stroke);
   if(length==1) place(f,176+i,x*unit,y*unit,unit,shade,opxy::draw::Paint::stroke);
 } else if(length==3) place(f,184+i,x*unit,y*unit,unit,shade,opxy::draw::Paint::fill_and_stroke);
}
inline void display(DisplayState& state, const opxy::SynthScreenInput& input, Frame& f) {
 using namespace opxy; using namespace opxy::draw;
 const char* const titles[8]={"Tempo","Accident","Low","High","Track","Diff","Lengths","Octave"};
 const u8 pages[2][4]={{0,1,2,3},{4,5,6,7}};
 static const char* const modes[5]={"OFF","1","2","3","SIGN"};
 static const char* const octave_labels[4]={"-2","-1","0","+1"};
 char values[8][header_capacity]={};
 const unsigned octave_choice=word_value(input.slots()[7])*4u/32768u;
 const int octave=static_cast<int>(octave_choice)-2;
 const bool bass=octave<0;
 const unsigned tempo=word_value(input.slots()[0])*180u/32767u;
 if(tempo) number(values[0],tempo); else copy(values[0],header_capacity,"WAIT");
 const unsigned mode_value=word_value(input.slots()[1])*5u/32768u;
 copy(values[1],header_capacity,modes[mode_value<5?mode_value:4]);
 note_name(values[2],transposed(53u+word_value(input.slots()[2])*23u/32767u,octave));
 note_name(values[3],transposed(53u+word_value(input.slots()[3])*23u/32767u,octave));
 const unsigned track=word_value(input.slots()[4])*9u/32768u;
 if(track) number(values[4],track); else copy(values[4],header_capacity,"OFF");
 number(values[5],1u+word_value(input.slots()[5])*5u/32768u);
 const unsigned length_mode=word_value(input.slots()[6])*4u/32768u;
 if(!length_mode) copy(values[6],header_capacity,"OFF"); else number(values[6],length_mode);
 copy(values[7],header_capacity,octave_labels[octave_choice<4?octave_choice:3]);
 page_header(state.header,input,f,titles,values,23,pages);
 for(unsigned i=94;i<=96;++i) { if(bass) hide(f,i); else place(f,i,0,0,unit,0,opxy::draw::Paint::keep); }
 for(unsigned i=97;i<=99;++i) { if(bass) place(f,i,0,0,unit,0,opxy::draw::Paint::keep); else hide(f,i); }
 u32 a=static_cast<u32>(control::from_control(0)), b=static_cast<u32>(control::from_control(1));
 const u32 status=static_cast<u32>(control::from_control(2));
 const u32 feedback=static_cast<u32>(control::from_control(3));
 const u32 grades=static_cast<u32>(control::from_control(4));
 const bool preview=!a && !b;
 if(preview) {a=0x0c090700u;b=0x1714110fu;}
 const unsigned mode=(status>>13)&7u, signature=(status>>9)&15u;
 static const char* const key_names[12]={
   "C maj / A min", "G maj / E min", "D maj / B min", "A maj / F# min",
   "E maj / C# min", "B maj / G# min", "F# maj / D# min", "F maj / D min",
   "Bb maj / G min", "Eb maj / C min", "Ab maj / F min", "Db maj / Bb min"
 };
 text(f,23,20*unit,95*unit,unit,mode==4 && signature<12 ? key_names[signature] : "");
 const int count=mode==4 ? signature_count(signature) : 0;
 const bool flats=count<0;
 const int spacing=mode==4 ? 43 : 48;
 const int left=mode==4 ? 118 : 55;
 const int origin=mode==4 ? 124 : 70;
 if(tempo) place(f,192,origin*unit,141*unit,unit,0,opxy::draw::Paint::keep); else hide(f,192);
 const unsigned index=status&7u, phase=(status>>16)&255u;
 const unsigned flat_bits=((status>>3)&31u) | ((status>>29)<<5);
 const int scroll=tempo ? static_cast<int>(index)*spacing+static_cast<int>(phase)*spacing/256 : 0;
 static const unsigned sharp_notes[6]={77,72,79,74,69,76};
 static const unsigned flat_notes[6]={71,76,69,74,67,72};
 static const unsigned bass_sharps[6]={53,48,55,50,45,52};
 static const unsigned bass_flats[6]={47,52,45,50,43,48};
 for(unsigned i=0;i<6;++i) {
   hide(f,9+i);
   const bool visible=static_cast<int>(i)<(flats?-count:count);
   const int x=48+static_cast<int>(i)*10;
   const int y=pitch_y(bass?(flats?bass_flats[i]:bass_sharps[i]):(flats?flat_notes[i]:sharp_notes[i]),false,bass);
   text(f,25+i,x*unit,(y+4)*unit,unit,visible && !flats ? "#" : "");
   if(visible && flats) place(f,9+i,x*unit,y*unit,unit,0,opxy::draw::Paint::stroke);
 }
 for(unsigned i=164;i<168;++i) hide(f,i);
 for(unsigned i=0;i<8;++i) {
   const unsigned label=i<7 ? 16+i : 31;
   text(f,label,640*unit,320*unit,unit,"");
   hide(f,15+i);
   const unsigned marker=i==0?8:30+i;
   hide(f,marker); hide(f,38+i); hide(f,46+i); hide(f,54+i);
   hide(f,62+i); hide(f,70+i); hide(f,78+i); hide(f,86+i);
   hide(f,168+i); hide(f,176+i); hide(f,184+i);
   for(unsigned j=0;j<4;++j) { hide(f,100+i*4+j); hide(f,132+i*4+j); }
   const unsigned packed=((i<4?a:b)>>((i%4)*8))&255u;
   const unsigned pitch=packed&31u, length=(packed>>5)&3u;
   if(pitch>=24) {hide(f,i);continue;}
   const unsigned n=pitch+53;
   const bool note_flat=mode>=2 && mode<4 && ((flat_bits>>i)&1u);
   const int x=origin+static_cast<int>(i)*spacing-scroll;
   const int y=note_flat ? pitch_y(transposed(n,octave),true,bass) : staff_y(transposed(n,octave),mode,signature,bass);
   if(x<left || x>455) {hide(f,i);continue;}
   const unsigned code=preview?31u:((packed>>7)<<4)|((feedback>>(i*4))&15u);
   const unsigned played=code<24 ? code+53 : 255;
   const unsigned grade=(grades>>(i*3))&7u;
   static const char* const labels[5]={"","EARLY","LATE","GOOD","PERFECT"};
   if(played>=53 && played<=76 && played!=n) {
     hide(f,i);
     const int played_y=staff_y(transposed(played,octave),mode,signature,bass);
     if(tempo && grade<5 && grade) text(f,label,(x-14)*unit,108*unit,unit,labels[grade]);
     ledgers(f,132+i*4,x,played_y);
     place(f,marker,x*unit,played_y*unit,unit,2,opxy::draw::Paint::fill_and_stroke);
     length_glyph(f,i,marker,x,played_y,length,2);
     if(black_key(played)) {
       if(flats) place(f,46+i,(x-13)*unit,played_y*unit,unit,2,opxy::draw::Paint::stroke);
       else for(unsigned part=0;part<4;++part)
         place(f,(part==0?38:54+part*8)+i,(x-13)*unit,played_y*unit,unit,2,opxy::draw::Paint::fill_and_stroke);
     }
     continue;
   }
   ledgers(f,100+i*4,x,y);
   if(tempo && grade<5 && grade) text(f,label,(x-14)*unit,108*unit,unit,labels[grade]);
   const unsigned shade=played==n ? (tempo && (grade==1 || grade==2) ? 1u : 0u) : 3u;
   place(f,i,x*unit,y*unit,unit,shade,opxy::draw::Paint::fill_and_stroke);
   length_glyph(f,i,i,x,y,length,shade);
   const bool sharp=mode!=4 && black_key(n) && !note_flat;
   if(note_flat && black_key(n)) place(f,46+i,(x-13)*unit,y*unit,unit,shade,opxy::draw::Paint::stroke);
   if(sharp) for(unsigned part=0;part<4;++part)
     place(f,(part==0?38:54+part*8)+i,(x-13)*unit,y*unit,unit,shade,opxy::draw::Paint::fill_and_stroke);
 }
 const bool no_notes=(a&0x1f1f1f1fu)==0x1f1f1f1fu && (b&0x1f1f1f1fu)==0x1f1f1f1fu;
 text(f,24,8*unit,211*unit,unit,no_notes ? "NO NOTES IN RANGE" : "");
}
}
