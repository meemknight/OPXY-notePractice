#pragma once
#include <opxy/core/Types.hpp>
namespace notepractice {
struct Game {
    opxy::u32 seed, elapsed, score, attempts, index, playing;
    opxy::u8 notes[8], played[8], lengths[8], grades[8], low, high, correct, mode, signature, valid, difficulty, length_mode, flat_bits, stream_count, next_signature;
};
// C, G, D, A, E, B, F-sharp, F, B-flat, E-flat, A-flat, D-flat.
inline int signature_count(unsigned key) {
    static const int counts[12] = {0,1,2,3,4,5,6,-1,-2,-3,-4,-5};
    return counts[key < 12 ? key : 0];
}
inline bool black_key(unsigned pitch) {
    const unsigned pc = pitch % 12;
    return pc==1 || pc==3 || pc==6 || pc==8 || pc==10;
}
static inline bool in_signature(unsigned pitch, unsigned key) {
    // Major-scale pitch classes, indexed by key signature above.
    static const unsigned tonic[12] = {0,7,2,9,4,11,6,5,10,3,8,1};
    const unsigned interval=(pitch + 12 - tonic[key < 12 ? key : 0]) % 12;
    return interval==0 || interval==2 || interval==4 || interval==5 ||
           interval==7 || interval==9 || interval==11;
}
inline unsigned random(Game& g) {
    g.seed=g.seed*1664525u+1013904223u;
    return g.seed >> 8;
}
inline unsigned distance(unsigned a, unsigned b) { return a>b ? a-b : b-a; }
// The game stores key positions in the unshifted F3–E5 input range; octave
// shifts change the written pitch without moving the 24 key positions.
inline unsigned transposed(unsigned key, int octaves) { return static_cast<unsigned>(static_cast<int>(key)+12*octaves); }
inline void new_bar(Game& g, unsigned previous=255, bool keep_signature=false, unsigned restrict_signature=255) {
    // Preserve the trailing run before this bar overwrites the previous one.
    unsigned run=0;
    if(previous<=127 && g.notes[7]==previous)
        for(unsigned j=8;j>0 && g.notes[j-1]==previous;--j) ++run;
    g.flat_bits=0;
    if(g.mode==4 && !keep_signature) {
        unsigned keys[12], count=0;
        for(unsigned key=0;key<12;++key) {
            bool fits=false;
            for(unsigned p=g.low;p<=g.high;++p) if(in_signature(p,key)) { fits=true; break; }
            if(fits && key!=g.signature) keys[count++]=key;
        }
        // Every pitch belongs to several keys, even for a one-note range.
        if(count) g.signature=static_cast<opxy::u8>(keys[random(g)%count]);
    } else if(g.mode!=4) g.signature=0;
    unsigned natural[24], chromatic[24], allowed[24], nn=0, nc=0, na=0;
    for(unsigned p=g.low;p<=g.high;++p) {
        if(g.mode==4) { if(in_signature(p,g.signature) && (restrict_signature>=12 || in_signature(p,restrict_signature))) {natural[nn++]=p; allowed[na++]=p;} }
        else if(black_key(p)) {chromatic[nc++]=p; if(g.mode) allowed[na++]=p;}
        else {natural[nn++]=p; allowed[na++]=p;}
    }
    g.valid=static_cast<opxy::u8>(nn || (g.mode>0 && g.mode<4 && nc));
    // Middle levels use short, varied four-note motifs. Offsets are scale
    // positions, not semitones, so the current key and range remain in force.
    static const int motifs[3][3][4]={
        {{0,2,0,2},{0,2,3,2},{0,0,2,3}},
        {{0,3,0,4},{0,3,2,4},{0,2,4,2}},
        {{0,4,0,6},{0,4,2,5},{0,3,5,1}}
    };
    unsigned anchor=0, motif=0; int direction=1;
    for(unsigned i=0;i<8;++i) {
        g.played[i]=255;
        g.grades[i]=0;
        // 0 quarter, 1 half, 2 whole, 3 eighth; whole notes remain rare.
        const unsigned roll=g.length_mode ? random(g)%100 : 0;
        g.lengths[i]=!g.length_mode ? 0 : roll<5 ? 2 :
                     g.length_mode==1 ? (roll<75 ? 1 : 0) :
                     g.length_mode==2 ? (roll<45 ? 1 : roll<85 ? 0 : 3) :
                     (roll<25 ? 1 : roll<60 ? 0 : 3);
        if(!g.valid) { g.notes[i]=255; continue; }
        const unsigned accidental_chance=g.mode==1 ? 30 : g.mode==2 ? 55 : 75;
        const bool accidental=g.mode>0 && g.mode<4 && nc &&
            (!nn || random(g)%100 < accidental_chance);
        const unsigned* pool=accidental ? chromatic : natural;
        unsigned count=accidental ? nc : nn;
        unsigned before=i ? g.notes[i-1] : previous;
        if(before>127) {
            g.notes[i]=static_cast<opxy::u8>(pool[random(g)%count]);
        } else if(g.difficulty==4) {
            // Prefer a large jump and avoid repeats, with a bounded fallback
            // for a narrow range or a sparse accidental category.
            unsigned candidates[24], n=0, farthest=0;
            for(unsigned j=0;j<count;++j) {
                const unsigned d=distance(pool[j],before);
                if(d>=7) candidates[n++]=pool[j];
                if(d>farthest) farthest=d;
            }
            if(!n) for(unsigned j=0;j<count;++j)
                if(distance(pool[j],before)==farthest) candidates[n++]=pool[j];
            g.notes[i]=static_cast<opxy::u8>(candidates[random(g)%n]);
        } else {
            static const unsigned max_jump[4]={3,3,3,10};
            const unsigned limit=max_jump[g.difficulty];
            unsigned near[24], n=0;
            for(unsigned j=0;j<count;++j) if(distance(pool[j],before)<=limit) near[n++]=pool[j];
            // Difficulty 2 occasionally takes a major-third leap when the
            // selected pitch pool contains one; otherwise keep the small walk.
            unsigned thirds[24], fifths[24], nt=0, nf=0;
            if(g.difficulty==1 || g.difficulty==2) {
                for(unsigned j=0;j<count;++j) if(distance(pool[j],before)==4) thirds[nt++]=pool[j];
                if(g.difficulty==2)
                    for(unsigned j=0;j<count;++j) if(distance(pool[j],before)==5) fifths[nf++]=pool[j];
            }
            // On easy, preserving a small interval takes precedence over the
            // requested accidental ratio if the selected range is very narrow.
            if(!n && g.difficulty<=2) {
                for(unsigned j=0;j<na;++j) if(distance(allowed[j],before)<=limit) near[n++]=allowed[j];
            }
            if(!n) for(unsigned j=0;j<count;++j) near[n++]=pool[j];
            int target=static_cast<int>(before);
            if(g.difficulty==0) {
                const unsigned walk=random(g)%4;
                target += walk==0 ? 0 : walk==1 ? -2 : 2;
            } else if(i%4) {
                const int chromatic_steps=(g.mode>0 && g.mode<4) ? 2 : 1;
                int wanted=static_cast<int>(anchor)+direction*chromatic_steps*motifs[g.difficulty-1][motif][i%4];
                if(wanted<0) wanted=0;
                if(wanted>=static_cast<int>(na)) wanted=static_cast<int>(na)-1;
                target=static_cast<int>(allowed[wanted]);
            }
            unsigned choices[24]={}, nchoices=0, best=256;
            for(unsigned j=0;j<n;++j) {
                const unsigned d=distance(near[j],static_cast<unsigned>(target<0 ? 0 : target));
                if(d<best) {best=d; nchoices=0;}
                if(d==best) choices[nchoices++]=near[j];
            }
            if(g.difficulty==2) {
                const unsigned roll=random(g)%100;
                if(nf && roll<3) g.notes[i]=static_cast<opxy::u8>(fifths[random(g)%nf]);
                else if(nt && roll<23) g.notes[i]=static_cast<opxy::u8>(thirds[random(g)%nt]);
                else g.notes[i]=static_cast<opxy::u8>(choices[random(g)%nchoices]);
            } else if(nt && random(g)%10==0) g.notes[i]=static_cast<opxy::u8>(thirds[random(g)%nt]);
            else g.notes[i]=static_cast<opxy::u8>(choices[random(g)%nchoices]);
        }
        // Prefer an alternative within this level's interval limit, even if
        // that means choosing outside this note's accidental category.
        if(run>=3 && g.notes[i]==before) {
            const unsigned limit=g.difficulty==0 ? 3 : g.difficulty==1 ? 4 :
                                 g.difficulty==2 ? 5 : g.difficulty==3 ? 10 : 127;
            unsigned options[24], noptions=0;
            for(unsigned j=0;j<na;++j)
                if(allowed[j]!=before && distance(allowed[j],before)<=limit) options[noptions++]=allowed[j];
            if(g.difficulty==2 && noptions) {
                unsigned nearest=128;
                for(unsigned j=0;j<noptions;++j)
                    if(distance(options[j],before)<nearest) nearest=distance(options[j],before);
                unsigned kept=0;
                for(unsigned j=0;j<noptions;++j)
                    if(distance(options[j],before)==nearest) options[kept++]=options[j];
                noptions=kept;
            }
            if(noptions) g.notes[i]=static_cast<opxy::u8>(options[random(g)%noptions]);
        }
        run=g.notes[i]==before ? run+1 : 1;
        if((g.mode==2 || g.mode==3) && black_key(g.notes[i]) && random(g)%2)
            g.flat_bits |= static_cast<opxy::u8>(1u<<i);
        if(i%4==0 && g.difficulty>0 && g.difficulty<4) {
            anchor=0;
            for(unsigned j=0;j<na;++j) if(allowed[j]==g.notes[i]) {anchor=j; break;}
            motif=random(g)%3; direction=random(g)%2 ? 1 : -1;
        }
    }
    g.index=0; g.elapsed=0; g.correct=0; g.stream_count=0; g.next_signature=255;
}
inline void reset(Game& g) { g={}; g.seed=1; g.low=53; g.high=76; new_bar(g); }
inline void configure(Game& g, unsigned low, unsigned high, unsigned mode, unsigned difficulty) {
    if(low<53) low=53;
    if(high>76) high=76;
    if(low>high) low=high;
    if(mode>4) mode=4;
    if(difficulty>4) difficulty=4;
    if(g.low!=low || g.high!=high || g.mode!=mode || g.difficulty!=difficulty) {
        g.low=static_cast<opxy::u8>(low); g.high=static_cast<opxy::u8>(high);
        g.mode=static_cast<opxy::u8>(mode); g.difficulty=static_cast<opxy::u8>(difficulty); new_bar(g);
    }
}
inline void configure(Game& g, unsigned low, unsigned high, unsigned mode) { configure(g,low,high,mode,g.difficulty); }
inline void range(Game& g, unsigned low, unsigned high) { configure(g,low,high,g.mode); }
inline void next(Game& g) {g.elapsed=0; g.correct=0; if(++g.index==8)new_bar(g,g.notes[7]);}
inline void next_stream(Game& g) {
    if(g.mode==4 && g.next_signature>=12) {
        unsigned keys[12], count=0;
        for(unsigned key=0;key<12;++key) if(key!=g.signature) {
            for(unsigned p=g.low;p<=g.high;++p)
                if(in_signature(p,g.signature) && in_signature(p,key)) { keys[count++]=key; break; }
        }
        g.next_signature=static_cast<opxy::u8>(count ? keys[random(g)%count] : g.signature);
    }
    Game fresh=g;
    new_bar(fresh,g.notes[7],true,g.mode==4 ? g.next_signature : 255);
    for(unsigned i=0;i<7;++i) {
        g.notes[i]=g.notes[i+1]; g.played[i]=g.played[i+1]; g.lengths[i]=g.lengths[i+1]; g.grades[i]=g.grades[i+1];
    }
    g.notes[7]=fresh.notes[0]; g.played[7]=255; g.lengths[7]=fresh.lengths[0]; g.grades[7]=0;
    g.flat_bits=static_cast<opxy::u8>((g.flat_bits>>1) | ((fresh.flat_bits&1u)<<7));
    g.seed=fresh.seed; g.index=0; g.elapsed=0; g.correct=g.played[0]!=255;
    if(++g.stream_count==8) {
        if(g.mode==4 && g.next_signature<12) g.signature=g.next_signature;
        g.stream_count=0; g.next_signature=255;
    }
}
inline unsigned length_us(unsigned length, unsigned tempo) {
    const unsigned beat=60000000u/tempo;
    switch(length) {
        case 1: return beat*2;
        case 2: return beat*4;
        case 3: return beat/2;
        default: return beat;
    }
}
inline unsigned note_us(const Game& g, unsigned tempo) { return length_us(g.lengths[g.index],tempo); }
inline unsigned scroll_phase(const Game& g, unsigned tempo) {
    const unsigned phase=g.elapsed/(note_us(g,tempo)/256u);
    return phase<256 ? phase : 255u;
}
// The first note is no longer playable once its center is clipped off the
// left of the staff. Use the same integer geometry as the display.
inline void expire_clipped_note(Game& g, unsigned tempo) {
    const unsigned spacing=g.mode==4 ? 43u : 48u;
    const unsigned margin=g.mode==4 ? 6u : 15u;
    if(!g.correct && (scroll_phase(g,tempo)*spacing)/256u>margin) {
        ++g.attempts; g.correct=1;
    }
}
inline void note(Game& g, unsigned pitch, unsigned tempo) {
    if(!g.valid || (tempo && !g.playing) || pitch<53 || pitch>76) return;
    if(tempo) {
        expire_clipped_note(g,tempo);
        unsigned slot=0;
        while(slot<8 && (g.played[slot]!=255 || (slot==0 && g.correct))) ++slot;
        if(slot==8) return;
        unsigned grade;
        if(slot==0) grade=g.elapsed<=40000 ? 4 : g.elapsed<=150000 ? 3 : 2;
        else {
            unsigned until=note_us(g,tempo)-g.elapsed;
            for(unsigned i=1;i<slot;++i) until+=length_us(g.lengths[i],tempo);
            grade=until<=40000 ? 4 : until<=150000 ? 3 : 1;
        }
        ++g.attempts; g.played[slot]=static_cast<opxy::u8>(pitch); g.grades[slot]=static_cast<opxy::u8>(grade);
        if(pitch==g.notes[slot]) ++g.score;
        if(slot==0) g.correct=1;
        return;
    }
    ++g.attempts;
    g.played[g.index]=static_cast<opxy::u8>(pitch);
    if(pitch==g.notes[g.index]) ++g.score;
    next(g);
}
inline void tick(Game& g, unsigned us, unsigned tempo) {
    if(!g.valid || !g.playing || !tempo)return;
    g.elapsed+=us;
    while(g.elapsed>=note_us(g,tempo)) {
        const unsigned rest=g.elapsed-note_us(g,tempo);
        if(!g.correct)++g.attempts;
        next_stream(g); g.elapsed=rest;
    }
    expire_clipped_note(g,tempo);
}
}
