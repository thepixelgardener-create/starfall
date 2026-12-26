#version 450 core
layout(binding = 0) uniform sampler2D grain;
layout(binding = 1) uniform sampler2D warp_grid;
layout(location = 0) uniform vec4 scene; // time, aspect, sector, title
layout(location = 1) uniform float course;
layout(location = 2) uniform vec2 flight; // surge, ship pan
layout(location = 3) uniform float beat;  // 125 BPM synthwave pulse [0..1]
in vec2 uv;
out vec4 color;

float noise(vec2 p){return texture(grain,p/256.).x;}
float fbm(vec2 p){
    mat2 m=mat2(1.66,1.32,-1.32,1.66);
    float v=.52*noise(p);
    p=m*p; v+=.26*noise(p);
    p=m*p; v+=.135*noise(p);
    p=m*p; v+=.07*noise(p);
    return v;
}
vec3 sky(vec2 p,vec3 violet,vec3 blue,float t) {
    // Deep far nebula layer (slow pan) + mid drifting gas curtain (faster pan).
    vec2 q=p+vec2(flight.y*.018,-.008*t);
    float dust=fbm(q*3.1);
    float gas=fbm(q*6.+dust*3.5);
    float band=q.x*.36+p.y-.13+.20*sin(q.x*4.+t*.05)+.75*(dust-.45);
    float clouds=exp(-abs(band)*4.5);
    float layer=smoothstep(.23,.87,gas)*(.12+clouds);
    float streak=fbm((q+vec2(0.,gas*.156))*vec2(5.,26.));
    // Nearer wispy parallax nebula veil.
    vec2 q2=p+vec2(flight.y*.078,-.034*t);
    float veil=smoothstep(.42,.88,fbm(q2*4.4+vec2(dust*1.4,0.)));
    float pulse=1.+.10*beat;
    return vec3(.0018,.003,.012)+violet*(layer*layer*.39*pulse+smoothstep(.45,.9,dust)*.046+veil*.07)
          +blue*(layer*pow(streak,4.)*(2.25+.24*beat)+veil*veil*.14);
}
vec3 star(vec2 p,float scale,float t,float k,float pan_k){
    p.x+=flight.y*pan_k;
    p.y-=t*(.014+.0075*k);
    vec2 v=p*scale;
    vec2 cell=floor(v);
    vec3 rnd=texture(grain,(cell+.5)/256.).rgb;
    vec2 s=fract(v)-.22-rnd.xy*.56;
    s.y/=1.+min(flight.x,.55)*(3.5+k*1.1);
    float r=dot(s,s)*(.74+.7*rnd.y);
    float l=smoothstep(.65,1.,rnd.b);
    return mix(vec3(.23,.58,1.),vec3(1.,.81,.58),rnd.x)*l*
       (.66+.33*sin(t*(1.7+k*.2)+rnd.x*226.))*(.48*exp(-r*620.)+1.6*exp(-r*1900.)+.044*exp(-r*80.));
}
vec3 starfield5(vec2 p,float t){
    return star(p,34.,t,.7,.010)*.72
         + star(p+.2,54.,t,1.8,.024)*.50
         + star(p-.15,24.,t,3.4,.052)*.88
         + star(p-.4,13.,t,6.2,.105)*.92
         + star(p+.33,7.5,t,10.5,.185)*.62;
}
// Background parallax asteroid/ice silhouettes for Shard Belt & Cryo Drift.
vec3 belt_rocks(vec2 p,float scale,float speed,float pan_k,float t,vec3 body_col,vec3 rim_col){
    vec2 q=p+vec2(flight.y*pan_k,-t*speed);
    vec2 g=q*scale;
    vec2 cell=floor(g);
    vec3 rnd=texture(grain,(cell+.5)/256.).rgb;
    if(rnd.b<.56) return vec3(0.);
    vec2 d=fract(g)-.5-(rnd.xy-.5)*.38;
    float a=atan(d.y,d.x)+t*(rnd.x-.5)*1.6;
    float rad=.15+.11*rnd.y+.035*sin(a*3.+rnd.b*19.)+.02*cos(a*5.-rnd.x*11.);
    float dist=length(d);
    float mask=1.-smoothstep(rad-.025,rad+.012,dist);
    if(mask<=.001) return vec3(0.);
    vec2 n=d/max(.001,dist);
    float rim=pow(max(0.,dot(n,normalize(vec2(-.7,-.6)))),2.5)*smoothstep(rad*.45,rad,dist);
    return (body_col+rim_col*(rim*.56+.05))*mask;
}
vec3 warp_glow(vec2 warped_uv,float strain,vec3 col_a,vec3 col_b){
    if(strain<=.0008) return vec3(0.);
    vec2 gx=abs(fract(warped_uv*vec2(64.,36.))-.5);
    float lines=smoothstep(.42,.50,max(gx.x,gx.y));
    float energy=clamp(strain*58.,0.,1.);
    return mix(col_a,col_b,.45)*energy*(.14+.75*lines);
}
// Sector 4 (index 3): Low-orbit planetary canyon surface with terraced terrain, rivers, clouds, and wind.
float planet_h(vec2 g){
    float ridge=1.-abs(fbm(g*1.35)*2.-1.);
    float base=fbm(g*2.4+vec2(ridge*.65,-ridge*.4));
    float h=mix(base,ridge*ridge,.55);
    return mix(h,floor(h*7.)/7.,.26);
}
vec3 planet_surface(vec2 p,float t,float warp_surge){
    vec2 gp=p*1.45+vec2(flight.y*.045,-t*.135);
    float h=planet_h(gp);
    float hx=planet_h(gp+vec2(.022,0.));
    float hy=planet_h(gp+vec2(0.,.022));
    vec3 n=normalize(vec3((h-hx)*12.,(h-hy)*12.,1.));
    vec3 sun=normalize(vec3(-.68,-.45,.58));
    float ndl=max(0.,dot(n,sun));

    vec3 canyon=mix(vec3(.05,.04,.07),vec3(.24,.12,.09),smoothstep(.24,.58,h));
    vec3 mesa=mix(vec3(.34,.19,.13),vec3(.56,.34,.22),smoothstep(.58,.86,h));
    vec3 ground=mix(canyon,mesa,smoothstep(.48,.62,h))*(.30+1.15*ndl);

    // Glowing geothermal canyon rivers in deep valleys.
    float river=1.-smoothstep(.24,.33,h);
    float flow=fbm(gp*6.+vec2(0.,t*.45));
    ground+=vec3(.06,.78,.92)*river*(.45+.55*flow)*(1.+.22*beat);
    ground+=vec3(.88,.24,.08)*smoothstep(.30,.36,h)*river*.35;

    // Tiny orbital outpost lights perched on high plateaus.
    vec2 cg=floor(gp*18.);
    vec3 cr=texture(grain,(cg+.5)/256.).rgb;
    vec2 cf=fract(gp*18.)-.5;
    if(h>.66 && cr.b>.88){
        float lamp=exp(-dot(cf,cf)*75.)*(.6+.4*sin(t*5.+cr.x*40.));
        ground+=mix(vec3(1.,.72,.28),vec3(.35,.92,1.),step(.5,cr.r))*lamp*1.25;
    }

    // Cloud shadow projected on the canyon floor.
    vec2 cp=p*1.1+vec2(flight.y*.125,-t*.27);
    float csh=smoothstep(.48,.82,fbm(cp*2.4+vec2(.09,.07)));
    ground*=1.-csh*.44;

    // Mid-altitude sunlit cumulus cloud deck (2x scroll, 2.8x pan).
    float cloud=smoothstep(.47,.84,fbm(cp*2.4+vec2(fbm(cp*4.8)*.28,0.)));
    float cloud_lit=smoothstep(.45,.86,fbm((cp-vec2(.04,.03))*2.4));
    vec3 cloud_col=mix(vec3(.12,.16,.28),vec3(.78,.68,.64),cloud_lit)+vec3(.15,.22,.36)*beat*.3;
    vec3 col=mix(ground,cloud_col,cloud*.52);

    // High-altitude fast wind/cirrus wisps & glowing atmospheric ash (fastest pan).
    vec2 hp=p+vec2(flight.y*.23,-t*.58);
    float wisp=smoothstep(.58,.92,fbm(hp*vec2(2.6,6.5)));
    col+=vec3(.42,.58,.78)*wisp*.14;
    col+=star(p,16.,t,9.5,.24)*vec3(1.,.76,.52)*.35*(1.+warp_surge*1.5);
    return col;
}
// Sector 5 (index 4): Cryo Drift — Glacial ice world, shimmering aurora curtains & ice shards.
vec3 cryo_drift(vec2 p,float t,float aspect){
    vec3 indigo=vec3(.08,.24,.88), ice=vec3(.22,.92,1.);
    vec3 c=sky(p,indigo,ice,t)+starfield5(p,t);
    // Shimmering dual-layer aurora ribbons across the upper sky.
    vec2 ap=p+vec2(flight.y*.055,-t*.022);
    float wave1=sin(ap.x*3.6+t*.35+fbm(ap*2.5)*2.4)*.24;
    float wave2=cos(ap.x*5.2-t*.28+fbm(ap*3.8)*1.8)*.18;
    float curtain1=exp(-abs(ap.y+.12-wave1)*7.5)*(.55+.45*fbm(ap*vec2(9.,2.)));
    float curtain2=exp(-abs(ap.y-.18-wave2)*9.0)*(.50+.50*fbm(ap*vec2(12.,2.5)+t*.15));
    c+=vec3(.10,.95,.68)*curtain1*(.34+.12*beat)+vec3(.26,.58,1.)*curtain2*.28;
    // Drifting translucent ice shards at mid & near parallax.
    c+=belt_rocks(p,6.2,.052,.072,t,vec3(.02,.06,.11),vec3(.45,.92,1.))*.65;
    c+=belt_rocks(p+.41,3.5,.11,.155,t,vec3(.03,.08,.14),vec3(.65,.98,1.))*.85;
    // Fractured ice moon drifting across the right horizon.
    vec2 center=vec2(aspect*.33,-.32+course*.62);
    vec2 q=(p-center+vec2(.040*flight.y,0.))/.36;
    float r=length(q);
    vec3 sun=normalize(vec3(-.72,-.58,-.35));
    float side=max(0.,dot(q/max(.001,r),sun.xy));
    if(r<1.){
        vec3 n=vec3(q,sqrt(max(0.,1.-r*r)));
        float light=max(0.,dot(n,sun)+.22);
        float f=fbm(n.xy*8.+t*.02);
        float crack=exp(-abs(f-.50)*52.);
        vec3 frost=mix(vec3(.12,.38,.66),vec3(.74,.95,1.),smoothstep(.25,.78,f));
        c=vec3(.004,.012,.028)+frost*(.06+light*light*1.15)+vec3(.25,.95,1.)*crack*.35;
        c+=vec3(.55,.95,1.)*pow(side,3.)*(.38*pow(r,9.)+1.3*pow(r,64.));
    } else {
        c+=vec3(.35,.88,1.)*side*side*(.48*exp(-(r-1.)*40.)+.12*exp(-(r-1.)*6.));
    }
    return c;
}
// Sector 6 (index 5): Abyssal Core — Black hole event horizon, swirling accretion vortex & Einstein ring.
vec3 abyssal_core(vec2 p,float t,float aspect){
    vec3 crimson=vec3(.78,.06,.24), gold=vec3(1.,.46,.10);
    vec3 c=sky(p,crimson,gold,t)*.75+starfield5(p,t);
    vec2 center=vec2(0.,-.18+course*.34);
    vec2 q=p-center+vec2(.050*flight.y,0.);
    float r=length(q);
    float a=atan(q.y,q.x);
    // Gravitational lensing pinch around the event horizon.
    float horizon=.24;
    float lens=exp(-abs(r-horizon)*28.);
    vec2 disk_p=mat2(.96,.28,-.28,.96)*q;
    float dr=length(disk_p*vec2(1.,3.6));
    float swirl=fbm(vec2(dr*7.-t*.35,a*2.2+dr*6.-t*.9));
    float disk=smoothstep(.22,.34,dr)*(1.-smoothstep(.88,1.18,dr));
    vec3 hot=mix(crimson,gold,smoothstep(.3,.85,swirl));
    vec3 plasma=mix(hot,vec3(1.,.94,.78),pow(swirl,3.)*exp(-abs(dr-.42)*8.));
    // Accretion vortex & faint relativistic polar glow.
    float jet=exp(-abs(disk_p.x)*22.)*smoothstep(horizon*.8,horizon*3.4,abs(disk_p.y))*exp(-abs(disk_p.y)*1.8);
    c+=vec3(.45,.25,1.)*jet*(.26+.14*beat);
    if(r<horizon){
        // Pure dark event horizon swallowing starlight, rimmed by the photon sphere.
        c=vec3(.001,.001,.003);
        if(disk_p.y>0.) c+=plasma*disk*(.55+.55*swirl)*.85;
    } else {
        c+=plasma*disk*(.55+.65*swirl)*(1.+.16*beat);
    }
    // Blazing Einstein photon ring around the black hole edge.
    c+=mix(gold,vec3(1.,.95,.85),.55)*lens*(.95+.35*beat);
    c+=crimson*exp(-max(0.,r-horizon)*7.5)*.32;
    return c;
}

void main() {
    float t=scene.x, aspect=scene.y;
    bool title=scene.w>.5;
    int sector=int(scene.z)%6;
    // Reactive spring-grid warp (inspired by b2d/Swarm): explosions and bombs bend space-time.
    vec2 bend=title ? vec2(0.) : texture(warp_grid,uv).xy;
    float strain=length(bend);
    vec2 warped_uv=uv+bend;
    vec2 p=(warped_uv-.5)*vec2(aspect,1.);

    // Sector 4 (index 3): Low-orbit planetary surface level.
    if(!title && sector==3){
        vec3 c=planet_surface(p,t,flight.x)+warp_glow(warped_uv,strain,vec3(.25,.85,1.),vec3(1.,.55,.25));
        c*=.36*(1.-.36*dot(uv-.5,uv-.5));
        color=vec4(c,1.);
        return;
    }
    // Sector 5 (index 4): Cryo Drift.
    if(!title && sector==4){
        vec3 c=cryo_drift(p,t,aspect)+warp_glow(warped_uv,strain,vec3(.20,.95,1.),vec3(.30,.65,1.));
        c*=.29*(1.-.38*dot(uv-.5,uv-.5));
        color=vec4(c,1.);
        return;
    }
    // Sector 6 (index 5): Abyssal Core.
    if(!title && sector==5){
        vec3 c=abyssal_core(p,t,aspect)+warp_glow(warped_uv,strain,vec3(1.,.48,.12),vec3(.92,.12,.38));
        c*=.32*(1.-.38*dot(uv-.5,uv-.5));
        color=vec4(c,1.);
        return;
    }

    int space_sec=title ? 0 : sector;
    vec3 violet=space_sec==0?vec3(.44,.065,1.):space_sec==1?vec3(.82,.044,.18):vec3(.02,.53,.74);
    vec3 blue=space_sec==0?vec3(.035,.48,1.):space_sec==1?vec3(1.,.32,.08):vec3(.13,.88,.42);
    vec3 c=sky(p,violet,blue,t)+starfield5(p,t);

    if(!title && space_sec==1){
        // Mid and near parallax asteroid belt silhouettes.
        c+=belt_rocks(p,5.5,.045,.065,t,vec3(.028,.020,.022),vec3(1.,.36,.12))*.65;
        c+=belt_rocks(p+.37,3.1,.095,.140,t,vec3(.028,.020,.022),vec3(1.,.48,.18))*.85;
    }
    if(!title && space_sec==2){
        // Distant orbital superstructure girders gliding beneath the arena.
        vec2 gp=p+vec2(flight.y*.085,-t*.065);
        float beam_x=smoothstep(.45,.49,abs(fract(gp.x*2.2)-.5));
        float beam_y=smoothstep(.46,.495,abs(fract(gp.y*1.4)-.5));
        float truss=max(beam_x,beam_y);
        float conduit=exp(-abs(fract(gp.x*2.2)-.5)*90.)*(.45+.55*beat);
        c+=mix(vec3(.03,.12,.18),blue*.22,truss)*truss*.35+blue*conduit*.12;
    }

    c+=warp_glow(warped_uv,strain,blue,violet);

    // The local sun lights the terminator and the top side of an inclined ring.
    float scroll=title ? 0. : -.34+course*.62;
    vec2 center=title ? vec2(aspect*.388,.015) : vec2(aspect*(space_sec==1?-.345:.342),scroll);
    float radius=title ? .493 : (space_sec==2 ? .42 : .354);
    vec2 q=(p-center+vec2(.042*flight.y,0.))/radius;
    float r=length(q);
    vec3 sun=normalize(vec3(-.74,-.64,-.32));
    float side=max(0.,dot(q/max(.001,r),sun.xy));
    vec3 air=mix(blue,vec3(.52,.72,1.),.26);
    vec2 k=mat2(.91,.414,-.414,.91)*q;
    float rr=length(k*vec2(1.,4.8));
    float rings=smoothstep(1.165,1.21,rr)*(1.-smoothstep(1.64,1.71,rr));
    rings*=.32+noise(vec2(rr*195.,22.))*.54-.3*smoothstep(.0,.034,abs(rr-1.42));
    rings+=.65*exp(-abs(rr-1.77)*190.)+.48*exp(-abs(rr-1.14)*145.);
    if(space_sec==2){
        // A hollow artificial sun. Spokes and arc segments counter-rotate.
        float a=atan(q.y,q.x);
        float spoke=cos(36.*a+t*.38);
        float gap=smoothstep(-.8,-.4,cos(a*9.-t*.07));
        float ridges=sin(r*202.)*.31+.61;
        float outer=1.-smoothstep(.085,.096,abs(r-1.08));
        float inner=1.-smoothstep(.034,.04,abs(r-.82));
        vec3 mech=mix(blue,violet,.56+.42*spoke);
        c=mix(c,mech*(.019+.087*ridges*step(-.7,spoke)),outer);
        c+=mech*(.23*exp(-abs(r-.968)*132.)+.12*exp(-abs(r-1.22)*178.)*gap);
        c+=blue*(inner*(.035+.13*ridges)*gap+.038*exp(-abs(r-.82)*18.));
        float whorl=fbm(q*2.7+vec2(.4*cos(a*3.+t*.08),.4*sin(a*3.+t*.08)));
        c+=violet*exp(-r*r*5.)*whorl*.23;
        c+=blue*vec3(.44,.9,1.)*exp(-r*r*42.)*(.54+.08*beat);
        color=vec4(c*.31,1.);
        return;
    }
    if(r<1.){
        vec3 n=vec3(q,sqrt(max(0.,1.-r*r)));
        float light=max(0.,dot(n,sun)+.18);
        float warp=fbm(n.xy*9.+n.z*3.+t*.035);
        vec2 spin=vec2(q.x*3.+n.z+t*.08,k.y*14.+warp*2.);
        float gas=fbm(spin);
        float veins=sin(38.*k.y+gas*15.+warp*7.);
        float swirls=fbm(spin*3.2+gas*4.);
        vec3 surface=mix(violet*.39,blue,.12+.5*gas+.18*veins+.2*swirls);
        c=vec3(.002,.004,.018)+surface*((.024+light*light*1.34)*(.2+swirls));
        c+=air*pow(side,4.)*(.44*pow(r,12.)+1.7*pow(r,94.));
        c+=violet*pow(r,9.)*.085;
        if(space_sec==1){
            // Dark crust with slowly breaking seams of magma.
            float lava=fbm(10.*n.xy+warp*3.+n.z+.033*t);
            float cracks=abs(lava-.46);
            c*=.53;
            c+=vec3(.91,.095,.013)*(.035+.23*exp(-cracks*67.)*(1.+.16*beat)+.17*pow(r,11.));
        }
    } else {
        c+=air*side*side*(.56*exp(-(r-1.)*47.)+.14*exp(-(r-1.)*6.));
    }
    if(space_sec==1 && r>=1.){
        float arc=fbm(q*5.+t*.06);
        c+=vec3(.84,.152,.02)*exp(-(r-1.)*16.)*arc*.44;
    }
    if((r>=1. || k.y>0.) && space_sec!=1)
        c+=mix(violet,air,.57)*rings*max(.14,.66-.52*q.x);
    // Warm rising star with a fine horizontal flare.
    vec2 a=q-vec2(-.758,-.652);
    float d=length(a);
    c+=vec3(1.,.41,.2)*(.09/(.04+d)*exp(-d*3.)+
       .54*exp(-abs(a.y)*260.-abs(a.x)*3.));
    c+=vec3(2.,1.7,1.4)*exp(-d*d*1500.);
    if(title) c*=.29+.76*smoothstep(.15,.80,uv.x);
    else c*=.27;
    c*=1.-.38*dot(uv-.5,uv-.5);
    color=vec4(c,1.);
}
