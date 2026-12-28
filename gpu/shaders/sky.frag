#version 450 core
layout(binding = 0) uniform sampler2D grain;
layout(binding = 1) uniform sampler2D warp_grid;
layout(location = 0) uniform vec4 scene;      // time, aspect, sector, title
layout(location = 1) uniform float course;
layout(location = 2) uniform vec3 flight;     // surge, ship pan, accumulated dust displacement
layout(location = 3) uniform vec2 pulse_warp; // x = 125 BPM pulse [0..1], y = warp_active
layout(location = 4) uniform float faction;   // 0 Machines, 1 Space Aliens, 2 Tau, 3 Space SI
in vec2 uv;
out vec4 color;

vec3 grade_faction(vec3 c){
    int fac=int(faction+.5);
    if(fac==0) return c*vec3(1.06,.97,.90);
    if(fac==1) return c*vec3(.82,1.18,.95)+vec3(.003,.014,.008);
    if(fac==2) return c*vec3(.88,1.07,1.16)+vec3(.003,.009,.015);
    return c*vec3(1.10,.86,1.14)+vec3(.009,.003,.013);
}

const mat2 FBM_M = mat2(1.66, 1.32, -1.32, 1.66);
const vec2 ROCK_SUN = vec2(-0.7592566, -0.6507914);
// Front-3/4 cinematic sun vectors (+z lights ~65% of the visible planetary hemisphere with crisp terminator).
const vec3 PLANET_KEY = vec3(-0.6681531, -0.4454354, 0.5957166);
const vec3 ICE_KEY = vec3(-0.6928203, -0.4330127, 0.5766281);
const vec3 PLANET_SUN = vec3(-0.6788799, -0.4492588, 0.5790446);

float noise(vec2 p){return texture(grain,p*(1./256.)).x;}
float fbm2(vec2 p){
    p*=(1./256.);
    float v=.656*texture(grain,p).x;
    p=FBM_M*p; v+=.328*texture(grain,p).x;
    return v;
}
float fbm3(vec2 p){
    p*=(1./256.);
    float v=.557*texture(grain,p).x;
    p=FBM_M*p; v+=.279*texture(grain,p).x;
    p=FBM_M*p; v+=.145*texture(grain,p).x;
    return v;
}
float fbm(vec2 p){
    p*=(1./256.);
    float v=.52*texture(grain,p).x;
    p=FBM_M*p; v+=.26*texture(grain,p).x;
    p=FBM_M*p; v+=.135*texture(grain,p).x;
    p=FBM_M*p; v+=.07*texture(grain,p).x;
    return v;
}

// Layer 1 & 4: Deep volumetric cosmic nebula + mid-depth parallax gas veil.
vec3 sky(vec2 p,vec3 violet,vec3 blue,float t,float beat) {
    // Deep far nebula (Layer 1: pan 0.045)
    vec2 q=p+vec2(flight.y*.045,-.010*t);
    float dust=fbm3(q*3.1);
    float gas=fbm3(q*6.+dust*3.5);
    float band=q.x*.36+p.y-.13+.20*sin(q.x*4.+t*.05)+.75*(dust-.45);
    float clouds=exp(-abs(band)*4.5);
    float layer=smoothstep(.23,.87,gas)*(.12+clouds);
    float streak4=0.;
    if(layer>.004){
        float st=fbm3((q+vec2(0.,gas*.156))*vec2(5.,26.));
        float st2=st*st;
        streak4=st2*st2;
    }
    // Mid-depth parallax nebula veil (Layer 4: pan 0.24, faster drift)
    vec2 q2=p+vec2(flight.y*.24,-.048*t);
    float veil=smoothstep(.44,.88,fbm2(q2*4.0+vec2(dust*1.3,0.)));
    float pulse=1.+.10*beat;
    return vec3(.0020,.0036,.014)+violet*(layer*layer*.38*pulse+smoothstep(.45,.9,dust)*.048+veil*.085)
          +blue*(layer*streak4*(2.15+.22*beat)+veil*veil*.16);
}

vec3 star(vec2 p,float scale,float t,float k,float pan_k,float inv_stretch){
    p.x+=flight.y*pan_k;
    p.y-=t*(.016+.0105*k);
    vec2 v=p*scale;
    vec2 cell=floor(v);
    vec3 rnd=texelFetch(grain,ivec2(cell)&255,0).rgb;
    if(rnd.b<=.64) return vec3(0.);
    vec2 s=fract(v)-.22-rnd.xy*.56;
    s.y*=inv_stretch;
    float r=dot(s,s)*(.74+.7*rnd.y);
    if(r>.11) return vec3(0.);
    float l=smoothstep(.64,1.,rnd.b);
    float glow=.044*exp(-r*80.);
    if(r<.018) glow+=.48*exp(-r*620.);
    if(r<.006) glow+=1.6*exp(-r*1900.);
    return mix(vec3(.26,.62,1.),vec3(1.,.82,.60),rnd.x)*l*
       (.68+.32*sin(t*(1.7+k*.2)+rnd.x*226.))*glow;
}

// 5 deep-to-near starfield planes with bold parallax separation (pan 0.02 -> 0.52).
vec3 starfield5(vec2 p,float t){
    float surge=min(flight.x,.55);
    return star(p,36.,t,.7,.022,1./(1.+surge*4.27))*.70
         + star(p+.2,54.,t,1.9,.065,1./(1.+surge*5.48))*.52
         + star(p-.15,24.,t,3.8,.145,1./(1.+surge*7.24))*.88
         + star(p-.4,13.,t,7.0,.295,1./(1.+surge*10.32))*.92
         + star(p+.33,7.5,t,11.5,.520,1./(1.+surge*15.05))*.65;
}

// Layer 6: Fast foreground space-dust micro-streaks flying across the cockpit plane (pan 0.78!).
// Drawn OVER the planet & mid-ground silhouettes so lateral dodging sells vivid 3D parallax depth.
vec3 fore_dust(vec2 p,float t,vec3 tint){
    float surge=min(flight.x,.55);
    vec2 q=vec2(p.x+flight.y*.78,p.y-t*.38-flight.z);
    vec2 v=q*vec2(9.0,5.2);
    vec2 cell=floor(v);
    vec3 rnd=texelFetch(grain,ivec2(cell)&255,0).rgb;
    if(rnd.b<=.82) return vec3(0.);
    vec2 s=fract(v)-.25-rnd.xy*.50;
    s.y*=.22/(1.+surge*3.0);
    float r=dot(s,s);
    if(r>.05) return vec3(0.);
    float l=smoothstep(.82,1.,rnd.b);
    return mix(vec3(.75,.90,1.),tint,.45)*l*exp(-r*190.)*.34;
}

// Mid-ground parallax asteroid/ice/debris silhouettes (can occlude planets behind them!).
vec4 belt_rocks(vec2 p,float scale,float speed,float pan_k,float t,vec3 body_col,vec3 rim_col){
    vec2 q=p+vec2(flight.y*pan_k,-t*speed);
    vec2 g=q*scale;
    vec2 cell=floor(g);
    vec3 rnd=texelFetch(grain,ivec2(cell)&255,0).rgb;
    if(rnd.b<.58) return vec4(0.);
    vec2 d=fract(g)-.5-(rnd.xy-.5)*.38;
    float d2=dot(d,d);
    if(d2>.11) return vec4(0.);
    float dist=sqrt(d2);
    float a=atan(d.y,d.x)+t*(rnd.x-.5)*1.5;
    float rad=.15+.11*rnd.y+.035*sin(a*3.+rnd.b*19.)+.02*cos(a*5.-rnd.x*11.);
    float mask=1.-smoothstep(rad-.024,rad+.012,dist);
    if(mask<=.001) return vec4(0.);
    vec2 n=d/max(.001,dist);
    float rim=pow(max(0.,dot(n,ROCK_SUN)),2.4)*smoothstep(rad*.42,rad,dist);
    return vec4(body_col+rim_col*(rim*.62+.06),mask);
}

// Layer 3: Orbiting foreground moon (pan 0.24 vs planet's 0.11 -> visibly sweeps across the planet!).
vec4 orbit_moon(vec2 p,vec2 planet_center,float planet_r,float t,vec3 col_lit,vec3 col_dark,vec3 rim_col){
    vec2 m_pos=planet_center+vec2(-planet_r*1.12+sin(t*.07)*.08,planet_r*.52+cos(t*.07)*.04);
    float mr=planet_r*.23;
    vec2 mq=(p-m_pos+vec2(.24*flight.y,0.))/mr;
    float r=length(mq);
    if(r>=1.08) return vec4(0.);
    float edge=1.-smoothstep(.97,1.01,r);
    if(edge<=.001) return vec4(0.);
    vec3 n=vec3(mq/max(r,1.),sqrt(max(0.,1.-min(r*r,1.))));
    float lon=atan(n.x,n.z)+t*.05;
    float lat=asin(clamp(n.y,-1.,1.));
    float craters=fbm3(vec2(lon*5.5,lat*5.5));
    float detail=fbm2(vec2(lon*14.,lat*14.+craters*2.));
    float ndl=max(0.,dot(n,PLANET_KEY));
    float shade=smoothstep(-.08,.85,ndl);
    vec3 surf=mix(col_dark,col_lit,smoothstep(.28,.76,craters*.7+detail*.3));
    float fres=pow(1.-max(0.,n.z),3.0)*max(0.,dot(normalize(mq),PLANET_KEY.xy)+.35);
    vec3 c=surf*(.04+1.15*shade)+rim_col*fres*.45;
    return vec4(c,edge);
}

// Distant silhouetted orbital bridge girders gliding beneath the ship (multi-depth parallax).
vec4 orbital_truss(vec2 p,float scale_x,float scale_y,float pan_k,float speed,float t,vec3 steel,vec3 glow,float beat){
    vec2 gp=p+vec2(flight.y*pan_k,-t*speed);
    float fx=abs(fract(gp.x*scale_x)-.5);
    float fy=abs(fract(gp.y*scale_y)-.5);
    float bx=smoothstep(.455,.488,fx);
    float by=smoothstep(.465,.492,fy);
    float diag=smoothstep(.465,.494,abs(fract((gp.x*scale_x+gp.y*scale_y)*.5)-.5));
    float mask=max(max(bx,by),diag*.45);
    if(mask<=.002) return vec4(0.);
    float conduit=exp(-fx*110.)*(.5+.5*beat);
    vec3 c=steel*(.45+.55*max(bx,by))+glow*conduit*.38;
    return vec4(c,mask*.42);
}

vec3 warp_glow(vec2 warped_uv,float strain,vec3 col_a,vec3 col_b){
    if(strain<=.0008) return vec3(0.);
    vec2 gx=abs(fract(warped_uv*vec2(64.,36.))-.5);
    float lines=smoothstep(.42,.50,max(gx.x,gx.y));
    float energy=clamp(strain*58.,0.,1.);
    return mix(col_a,col_b,.45)*energy*(.14+.75*lines);
}

// Sector 4 (index 3): Low-orbit planetary canyon surface with terraced terrain, rivers, clouds, and wind.
vec3 planet_surface(vec2 p,float t,float warp_surge,float beat){
    vec2 gp=p*1.45+vec2(flight.y*.12,-t*.145);
    float ridge=1.-abs(fbm3(gp*1.35)*2.-1.);
    float base=fbm3(gp*2.4+vec2(ridge*.65,-ridge*.4));
    float h_smooth=mix(base,ridge*ridge,.55);
    float h=mix(h_smooth,floor(h_smooth*7.)/7.,.26);

    vec2 dgp=max(abs(vec2(dFdx(gp.x),dFdy(gp.y))),vec2(1e-5));
    vec2 g0=clamp(vec2(dFdx(h_smooth),dFdy(h_smooth))/dgp,vec2(-8.),vec2(8.));
    float ft=fract(h_smooth*7.);
    float lip=smoothstep(.82,.94,ft)*(1.-smoothstep(.94,1.,ft));
    vec2 grad=g0*(.74+5.5*lip);
    vec3 n=normalize(vec3(-grad*.30,1.));
    float ndl=max(0.,dot(n,PLANET_SUN));

    vec3 canyon=mix(vec3(.05,.04,.08),vec3(.26,.13,.10),smoothstep(.24,.58,h));
    vec3 mesa=mix(vec3(.36,.20,.14),vec3(.60,.36,.23),smoothstep(.58,.86,h));
    vec3 ground=mix(canyon,mesa,smoothstep(.48,.62,h))*(.30+1.18*ndl)*(1.-.38*lip);

    // Glowing geothermal canyon rivers in deep valleys.
    float river=1.-smoothstep(.24,.33,h);
    if(river>.001){
        float flow=fbm3(gp*6.+vec2(0.,t*.45));
        ground+=vec3(.06,.82,.96)*river*(.48+.52*flow)*(1.+.22*beat);
        ground+=vec3(.90,.26,.09)*smoothstep(.30,.36,h)*river*.35;
    }

    // Tiny orbital outpost lights perched on high plateaus.
    if(h>.66){
        vec2 cg=floor(gp*18.);
        vec3 cr=texelFetch(grain,ivec2(cg)&255,0).rgb;
        if(cr.b>.88){
            vec2 cf=fract(gp*18.)-.5;
            float lamp=exp(-dot(cf,cf)*75.)*(.6+.4*sin(t*5.+cr.x*40.));
            ground+=mix(vec3(1.,.74,.30),vec3(.35,.94,1.),step(.5,cr.r))*lamp*1.3;
        }
    }

    // Cloud shadow projected on the canyon floor (strong parallax offset vs ground).
    vec2 cp=p*1.1+vec2(flight.y*.32,-t*.29);
    float csh=smoothstep(.48,.82,fbm3(cp*2.4+vec2(.09,.07)));
    ground*=1.-csh*.48;

    // Mid-altitude sunlit cumulus cloud deck (2.6x horizontal parallax!).
    float cloud=smoothstep(.47,.84,fbm3(cp*2.4+vec2(fbm2(cp*4.8)*.28,0.)));
    vec3 col=ground;
    if(cloud>.001){
        float cloud_lit=smoothstep(.45,.86,fbm3((cp-vec2(.04,.03))*2.4));
        vec3 cloud_col=mix(vec3(.12,.16,.28),vec3(.82,.72,.66),cloud_lit)+vec3(.15,.22,.36)*beat*.3;
        col=mix(ground,cloud_col,cloud*.54);
    }

    // High-altitude fast wind/cirrus wisps & foreground atmospheric sparks (fastest parallax).
    vec2 hp=p+vec2(flight.y*.58,-t*.64);
    float wisp=smoothstep(.58,.92,fbm2(hp*vec2(2.6,6.5)));
    col+=vec3(.46,.62,.84)*wisp*.16;
    col+=fore_dust(p,t,vec3(1.,.78,.54))*(1.+warp_surge*1.4);
    return col;
}

// Sector 5 (index 4): Cryo Drift — True 3D spherical glacial world, aurora curtains & parallax ice fields.
vec3 cryo_drift(vec2 p,float t,float aspect,float beat){
    vec2 center=vec2(aspect*.33,-.32+course*.62);
    vec2 q=(p-center+vec2(.115*flight.y,0.))/.375;
    float r=length(q);
    vec3 indigo=vec3(.08,.24,.88), ice=vec3(.22,.92,1.);
    vec3 c;
    if(r<1.){
        // True 3D spherical glacial ocean world with sunlit glaciers, deep glowing ice trenches, and cloud layer.
        vec3 n=vec3(q,sqrt(max(0.,1.-r*r)));
        float lon=atan(n.x,n.z)+t*.024;
        float lat=asin(clamp(n.y,-1.,1.));
        vec2 sp=vec2(lon*2.6,lat*3.4);
        float cont=fbm(sp);
        float ridges=fbm3(sp*2.8+vec2(cont*1.8,-cont*1.1));
        float crack=exp(-abs(ridges-.50)*44.)*smoothstep(.36,.68,cont);
        float clouds=smoothstep(.52,.84,fbm3(vec2(lon*3.2+t*.045,lat*4.8)+vec2(cont*.7,0.)));

        float ndl=dot(n,ICE_KEY);
        float lit=smoothstep(-.12,.82,ndl);
        float dusk=(ndl-.04)*5.5;
        float twilight=exp(-dusk*dusk);

        vec3 ocean=mix(vec3(.03,.14,.34),vec3(.08,.36,.62),ridges);
        vec3 glacier=mix(vec3(.42,.74,.92),vec3(.92,.98,1.),smoothstep(.45,.82,cont+.18*ridges));
        vec3 surf=mix(ocean,glacier,smoothstep(.42,.58,cont));
        surf=mix(surf,vec3(.95,.99,1.),clouds*.45);

        // Specular sun glint on frozen seas + geothermal cyan fissures on night side.
        vec3 hvec=normalize(ICE_KEY+vec3(0.,0.,1.));
        float spec=pow(max(0.,dot(n,hvec)),36.)*(1.-smoothstep(.42,.56,cont))*(1.-clouds)*.65;
        float fres=pow(1.-max(0.,n.z),3.4);
        c=surf*(.05+1.22*lit)+vec3(.18,.90,1.)*twilight*.28+vec3(.65,.96,1.)*spec;
        c+=vec3(.18,.95,1.)*crack*(.35+.55*(1.-lit));
        c+=vec3(.38,.90,1.)*fres*(.25+1.05*max(0.,ndl+.25));
    } else {
        c=sky(p,indigo,ice,t,beat)+starfield5(p,t);
        // Shimmering dual-layer aurora ribbons with distinct parallax.
        vec2 ap=p+vec2(flight.y*.16,-t*.026);
        float wave1=sin(ap.x*3.6+t*.35+fbm2(ap*2.5)*2.4)*.24;
        float wave2=cos(ap.x*5.2-t*.28+fbm2(ap*3.8)*1.8)*.18;
        float band1=exp(-abs(ap.y+.12-wave1)*7.5);
        float band2=exp(-abs(ap.y-.18-wave2)*9.0);
        if(band1>.004) c+=vec3(.10,.96,.70)*band1*(.55+.45*fbm3(ap*vec2(9.,2.)))*(.36+.12*beat);
        if(band2>.004) c+=vec3(.28,.60,1.)*band2*(.50+.50*fbm3(ap*vec2(12.,2.5)+t*.15))*.30;
        // Soft backlit Rayleigh atmospheric halo around the ice world.
        float side=max(0.,dot(q/max(.001,r),ICE_KEY.xy)+.35);
        if(r<1.85) c+=vec3(.32,.88,1.)*side*(.52*exp(-(r-1.)*22.)+.14*exp(-(r-1.)*5.5));
    }
    // Orbiting ice moon in front of the planet (Layer 3: pan 0.24).
    vec4 moon=orbit_moon(p,center,.375,t,vec3(.78,.94,1.),vec3(.14,.28,.44),vec3(.45,.95,1.));
    if(moon.a>.001) c=mix(c,moon.rgb,moon.a);
    // Mid & near parallax ice shards passing in front of the planet (Layers 4 & 5).
    vec4 r1=belt_rocks(p,6.2,.058,.24,t,vec3(.03,.08,.15),vec3(.48,.94,1.));
    if(r1.a>.001) c=mix(c,r1.rgb,r1.a*.78);
    vec4 r2=belt_rocks(p+.41,3.5,.125,.48,t,vec3(.04,.10,.18),vec3(.70,.98,1.));
    if(r2.a>.001) c=mix(c,r2.rgb,r2.a*.88);
    c+=fore_dust(p,t,vec3(.55,.95,1.));
    return c;
}

// Sector 6 (index 5): Abyssal Core — Black hole event horizon, swirling accretion vortex & Einstein ring.
vec3 abyssal_core(vec2 p,float t,float beat){
    vec3 crimson=vec3(.78,.06,.24), gold=vec3(1.,.46,.10);
    vec2 center=vec2(0.,-.18+course*.34);
    vec2 q=p-center+vec2(.125*flight.y,0.);
    float r=length(q);
    float horizon=.24;
    vec2 disk_p=mat2(.96,.28,-.28,.96)*q;
    float dr=length(disk_p*vec2(1.,3.6));
    float disk=smoothstep(.22,.34,dr)*(1.-smoothstep(.88,1.18,dr));
    vec3 c;
    float doppler=clamp(-disk_p.x/max(dr,.15),-1.,1.);
    float beam=.88+.36*doppler;
    vec3 blue_shift=vec3(1.,.90,.96);
    if(r<horizon){
        c=vec3(.001,.001,.003);
        if(disk_p.y>0. && disk>.001){
            float a=atan(q.y,q.x);
            float swirl=fbm3(vec2(dr*7.-t*.35,a*2.2+dr*6.-t*.9));
            vec3 hot=mix(crimson,gold,smoothstep(.25,.85,swirl+.15*doppler));
            vec3 plasma=mix(hot,blue_shift,(swirl*swirl*swirl)*exp(-abs(dr-.42)*8.)+max(0.,doppler)*.22);
            c+=plasma*disk*(.55+.55*swirl)*beam*.88;
        }
    } else {
        float bend_k=(horizon*horizon)/max(r*r,horizon*horizon*.85);
        vec2 lensed_p=p-q*(.28*bend_k);
        c=sky(lensed_p,crimson,gold,t,beat)*.75+starfield5(lensed_p,t);
        if(abs(disk_p.x)<.35){
            float jet=exp(-abs(disk_p.x)*22.)*smoothstep(horizon*.8,horizon*3.4,abs(disk_p.y))*exp(-abs(disk_p.y)*1.8);
            c+=vec3(.45,.25,1.)*jet*(.26+.14*beat);
        }
        if(disk>.001){
            float a=atan(q.y,q.x);
            float swirl=fbm3(vec2(dr*7.-t*.35,a*2.2+dr*6.-t*.9));
            vec3 hot=mix(crimson,gold,smoothstep(.25,.85,swirl+.15*doppler));
            vec3 plasma=mix(hot,blue_shift,(swirl*swirl*swirl)*exp(-abs(dr-.42)*8.)+max(0.,doppler)*.22);
            c+=plasma*disk*(.55+.65*swirl)*beam*(1.+.16*beat);
        }
    }
    float lens=exp(-abs(r-horizon)*28.);
    float inner_ring=exp(-abs(r-horizon*1.045)*58.);
    c+=mix(gold,blue_shift,.45+max(0.,doppler)*.35)*lens*(.92+.32*beat)*(.92+.18*doppler);
    c+=vec3(.92,.96,1.)*inner_ring*(.42+.18*beat);
    if(r<horizon+1.0) c+=crimson*exp(-max(0.,r-horizon)*7.5)*.32;
    c+=fore_dust(p,t,vec3(1.,.55,.85));
    return c;
}

void main() {
    float t=scene.x, aspect=scene.y;
    bool title=scene.w>.5;
    int sector=int(scene.z)%6;
    float beat=pulse_warp.x;
    bool has_warp=!title && pulse_warp.y>.5;
    vec2 bend=has_warp ? texture(warp_grid,uv).xy : vec2(0.);
    float strain=has_warp ? length(bend) : 0.;
    vec2 warped_uv=uv+bend;
    vec2 p=(warped_uv-.5)*vec2(aspect,1.);

    // Hangar Orbital Dry-Dock backdrop: calm deep-space blueprint bay with clean contrast for the 3D ship.
    if(scene.w>1.5){
        vec3 c=sky(p,vec3(.06,.16,.44),vec3(.04,.36,.74),t*.28,0.)*.50+starfield5(p,t*.25)*.45;
        vec4 truss=orbital_truss(p,1.8,1.2,0.,.012,t,vec3(.03,.08,.16),vec3(.14,.62,.96),0.);
        if(truss.a>.001) c=mix(c,truss.rgb,truss.a*.48);
        vec2 g=abs(fract(p*vec2(7.0,7.0))-.5);
        float grid_major=smoothstep(.476,.498,max(g.x,g.y));
        float grid_minor=smoothstep(.482,.498,max(abs(fract(p.x*28.)-.5),abs(fract(p.y*28.)-.5)));
        c+=vec3(.03,.20,.38)*(grid_major*.15+grid_minor*.035);
        vec2 spot_c=aspect<1.15 ? vec2(0.,-.30) : vec2(-aspect*.268,-.04);
        float sd=length((p-spot_c)*vec2(1.12,1.0));
        c+=vec3(.04,.22,.42)*exp(-sd*sd*5.0);
        c=grade_faction(c);
        c*=1.-.36*dot(uv-.5,uv-.5);
        color=vec4(c,1.);
        return;
    }

    // Sector 4 (index 3): Low-orbit planetary surface level.
    if(!title && sector==3){
        vec3 c=planet_surface(p,t,flight.x,beat);
        if(has_warp) c+=warp_glow(warped_uv,strain,vec3(.25,.85,1.),vec3(1.,.55,.25));
        c=grade_faction(c*.38*(1.-.34*dot(uv-.5,uv-.5)));
        color=vec4(c,1.);
        return;
    }
    // Sector 5 (index 4): Cryo Drift.
    if(!title && sector==4){
        vec3 c=cryo_drift(p,t,aspect,beat);
        if(has_warp) c+=warp_glow(warped_uv,strain,vec3(.20,.95,1.),vec3(.30,.65,1.));
        c=grade_faction(c*.34*(1.-.36*dot(uv-.5,uv-.5)));
        color=vec4(c,1.);
        return;
    }
    // Sector 6 (index 5): Abyssal Core.
    if(!title && sector==5){
        vec3 c=abyssal_core(p,t,beat);
        if(has_warp) c+=warp_glow(warped_uv,strain,vec3(1.,.48,.12),vec3(.92,.12,.38));
        c=grade_faction(c*.34*(1.-.36*dot(uv-.5,uv-.5)));
        color=vec4(c,1.);
        return;
    }

    int space_sec=title ? 0 : sector;
    vec3 violet=space_sec==0?vec3(.44,.075,1.):space_sec==1?vec3(.82,.055,.18):vec3(.02,.55,.78);
    vec3 blue=space_sec==0?vec3(.045,.52,1.):space_sec==1?vec3(1.,.34,.08):vec3(.14,.90,.44);
    vec3 air=mix(blue,vec3(.56,.78,1.),.34);

    // Layer 2: Mega-planet / Dyson core at strong horizontal parallax (0.115 vs nebula 0.045 & moon 0.24).
    float scroll=title ? 0. : -.34+course*.62;
    vec2 center=title ? vec2(aspect*.375,.02) : vec2(aspect*(space_sec==1?-.335:.335),scroll);
    float radius=title ? .485 : (space_sec==2 ? .42 : .375);
    vec2 q=(p-center+vec2(.115*flight.y,0.))/radius;
    float r=length(q);

    if(space_sec==2){
        vec3 c=sky(p,violet,blue,t,beat)+starfield5(p,t);
        // Multi-depth orbital superstructure girders at 2 parallax planes!
        vec4 t_far=orbital_truss(p,2.0,1.3,.18,.045,t,vec3(.04,.14,.22),blue,beat);
        if(t_far.a>.001) c=mix(c,t_far.rgb,t_far.a);
        if(has_warp) c+=warp_glow(warped_uv,strain,blue,violet);
        // Counter-rotating Dyson megastructure ring around a glowing plasma star.
        float a=atan(q.y,q.x);
        float spoke=cos(36.*a+t*.38);
        float gap=smoothstep(-.8,-.4,cos(a*9.-t*.07));
        float ridges=sin(r*202.)*.31+.61;
        float outer=1.-smoothstep(.085,.096,abs(r-1.08));
        float inner=1.-smoothstep(.034,.04,abs(r-.82));
        vec3 mech=mix(blue,violet,.56+.42*spoke);
        c=mix(c,mech*(.024+.11*ridges*step(-.7,spoke)),outer);
        c+=mech*(.28*exp(-abs(r-.968)*132.)+.14*exp(-abs(r-1.22)*178.)*gap);
        c+=blue*(inner*(.045+.15*ridges)*gap+.048*exp(-abs(r-.82)*18.));
        if(r<1.5){
            float whorl=fbm3(q*2.7+vec2(.4*cos(a*3.+t*.08),.4*sin(a*3.+t*.08)));
            c+=violet*exp(-r*r*5.)*whorl*.28;
            c+=blue*vec3(.50,.94,1.)*exp(-r*r*38.)*(.65+.10*beat);
        }
        // Near faster parallax girder frame passing over the Dyson core.
        vec4 t_near=orbital_truss(p+.31,1.15,.85,.42,.115,t,vec3(.02,.08,.14),vec3(.25,.92,1.),beat);
        if(t_near.a>.001) c=mix(c,t_near.rgb,t_near.a*.65);
        c+=fore_dust(p,t,blue);
        color=vec4(grade_faction(c*.34),1.);
        return;
    }

    // Tilted planetary ring coordinate frame.
    vec2 k=mat2(.91,.414,-.414,.91)*q;
    float side=max(0.,dot(q/max(.001,r),PLANET_KEY.xy));
    vec3 c;
    if(r<1.){
        // True 3D spherical planetary surface with rotating longitude/latitude, cloud bands, terminator & night lights!
        vec3 n=vec3(q,sqrt(max(0.,1.-r*r)));
        float lon=atan(n.x,n.z)+t*(space_sec==0?.026:.018);
        float lat=asin(clamp(n.y,-1.,1.));
        float ndl=dot(n,PLANET_KEY);
        float lit=smoothstep(-.14,.86,ndl);
        float dusk=(ndl-.02)*5.2;
        float twilight=exp(-dusk*dusk);
        float fres=pow(1.-max(0.,n.z),3.4);

        if(space_sec==0){
            // Rich multi-band Jovian/Saturnian Gas Giant with swirling storms, cloud layers & real ring shadow!
            float turb=fbm3(vec2(lon*3.2,lat*5.0));
            float eddy=fbm3(vec2(lon*6.5+turb*2.4,lat*11.0-turb*1.8));
            float lat_w=lat*6.5+turb*.75+.35*sin(lat*14.+lon*2.);
            float band_a=.5+.5*sin(lat_w*2.6);
            float band_b=.5+.5*cos(lat_w*4.9+eddy*2.2);

            vec3 deep_band=vec3(.09,.15,.36);
            vec3 mid_band=vec3(.22,.40,.72);
            vec3 warm_band=vec3(.78,.66,.54);
            vec3 cream_cloud=vec3(.92,.88,.84);
            vec3 surf=mix(deep_band,mid_band,smoothstep(.18,.82,band_a));
            surf=mix(surf,warm_band,smoothstep(.45,.90,band_b)*.58);
            surf=mix(surf,cream_cloud,smoothstep(.58,.92,eddy)*.42);

            // Signature swirling anticyclonic storm oval on the sunlit southern belt.
            vec2 storm_d=vec2(fract((lon+1.1)/6.2831853+.5)-.5,lat-.26)*vec2(3.8,6.8);
            float storm=exp(-dot(storm_d,storm_d)*4.5);
            surf=mix(surf,vec3(.94,.46,.32),storm*.65);

            // Real ring shadow cast across the planet's sunlit cloud tops!
            float ring_sh=1.;
            float sy=k.y-.16;
            if(abs(sy)<.22 && k.x>-1. && k.x<1.){
                float sh_r=length(vec2(k.x,sy*4.8));
                float band_sh=smoothstep(1.14,1.22,sh_r)*(1.-smoothstep(1.66,1.74,sh_r));
                float cassini=1.-.7*exp(-abs(sh_r-1.44)*45.);
                ring_sh=1.-.52*band_sh*cassini*smoothstep(-.1,.4,ndl);
            }

            c=surf*(.035+1.26*lit*ring_sh)+vec3(.96,.42,.26)*twilight*.20*ring_sh;
            // Warm atmospheric Rayleigh blue-cyan limb scatter on the sunlit crescent!
            c+=mix(vec3(.28,.74,1.),vec3(.78,.92,1.),lit)*fres*(.22+1.25*max(0.,ndl+.25));
            // Subtle night-side orbital station/aurora glow on the dark hemisphere.
            float night=1.-smoothstep(-.32,.08,ndl);
            float city=smoothstep(.82,.96,fbm2(vec2(lon*18.,lat*18.)));
            c+=vec3(.32,.86,1.)*night*city*.12;
        } else {
            // Theme 1: Shattered Volcanic Forge World — dark basalt plates with incandescent tectonic magma rifts!
            vec2 sp=vec2(lon*3.0,lat*3.6);
            float plate=fbm(sp);
            float fault=fbm3(sp*2.6+vec2(plate*2.0,-plate*1.4));
            float seam=abs(fault-.48);
            float magma=exp(-seam*42.)+exp(-abs(plate-.52)*34.)*.55;
            float ash=smoothstep(.56,.86,fbm3(vec2(lon*4.2+t*.04,lat*5.2)));

            vec3 basalt=mix(vec3(.07,.06,.09),vec3(.26,.18,.16),smoothstep(.22,.78,plate));
            vec3 highland=mix(basalt,vec3(.44,.28,.20),smoothstep(.58,.88,plate+.15*fault));
            vec3 surf=mix(highland,vec3(.30,.24,.26),ash*.42);

            c=surf*(.04+1.12*lit)+vec3(1.,.36,.12)*twilight*.24;
            // Glowing rivers of molten lava burning brilliantly across both day & night hemispheres!
            vec3 lava_col=mix(vec3(1.,.18,.03),vec3(1.,.82,.26),clamp(magma*.85,0.,1.));
            c+=lava_col*clamp(magma,0.,1.5)*(.58+.42*(1.-lit))*(1.+.16*beat);
            c+=vec3(1.,.44,.16)*fres*(.32+1.15*max(0.,ndl+.22));
        }
    } else {
        c=sky(p,violet,blue,t,beat)+starfield5(p,t);
        if(has_warp) c+=warp_glow(warped_uv,strain,blue,violet);
        // Soft sunlit Rayleigh atmospheric halo around the planet limb.
        float halo_k=max(0.,dot(q/max(.001,r),PLANET_KEY.xy)+.38);
        if(r<1.95){
            vec3 halo_col=space_sec==0 ? mix(air,vec3(.45,.86,1.),.5) : vec3(1.,.36,.10);
            c+=halo_col*halo_k*(.58*exp(-(r-1.)*22.)+.14*exp(-(r-1.)*5.5));
        }
        if(space_sec==1 && r<1.55){
            float arc=fbm3(q*5.+t*.06);
            c+=vec3(.96,.24,.04)*exp(-(r-1.)*15.)*arc*.48;
        }
    }

    // Crisp multi-band planetary rings (with real Cassini division & planet umbra shadow on the back half!).
    if(space_sec==0 && (r>=1. || k.y>0.)){
        float rr=length(k*vec2(1.,4.8));
        if(rr>1.08 && rr<1.94){
            float outer_fade=smoothstep(1.14,1.20,rr)*(1.-smoothstep(1.76,1.88,rr));
            float ringlets=.42+.36*sin(rr*135.)+.22*noise(vec2(rr*220.,22.));
            // Sharp dark Cassini gap around rr = 1.48.
            float gap=(rr-1.48)*34.;
            float cassini=1.-.85*exp(-gap*gap);
            float rings=outer_fade*ringlets*cassini;
            rings+=.55*exp(-abs(rr-1.82)*160.)+.42*exp(-abs(rr-1.15)*140.);
            // Planet casts a crisp eclipse shadow over the rear-right portion of its own rings!
            float umbra=k.y<0. ? 1.-smoothstep(.18,.82,q.x) : 1.0;
            float ring_lit=mix(.22,1.0,clamp(.74-.34*q.x,0.,1.))*mix(.12,1.0,umbra);
            vec3 rcol=mix(vec3(.52,.66,.92),vec3(.96,.84,.68),smoothstep(1.18,1.72,rr));
            float alpha=clamp(rings*.78,0.,1.);
            c=mix(c,c*.35+rcol*ring_lit*1.15,alpha);
        }
    }

    // Layer 3: Orbiting foreground moon (stronger parallax 0.24 than planet 0.115 -> real 3D separation!).
    if(!title){
        vec4 moon=space_sec==0
            ? orbit_moon(p,center,radius,t,vec3(.82,.84,.90),vec3(.18,.20,.28),vec3(.55,.86,1.))
            : orbit_moon(p,center,radius,t,vec3(.78,.54,.44),vec3(.16,.10,.12),vec3(1.,.46,.20));
        if(moon.a>.001) c=mix(c,moon.rgb,moon.a);
    }

    // Layer 4 & 5: Mid-ground & near parallax asteroid/debris silhouettes passing in front of the planet!
    if(!title){
        if(space_sec==1){
            vec4 b1=belt_rocks(p,5.2,.052,.24,t,vec3(.032,.022,.024),vec3(1.,.40,.14));
            if(b1.a>.001) c=mix(c,b1.rgb,b1.a*.82);
            vec4 b2=belt_rocks(p+.37,2.9,.115,.48,t,vec3(.028,.018,.020),vec3(1.,.54,.22));
            if(b2.a>.001) c=mix(c,b2.rgb,b2.a*.92);
        } else {
            // Subtle distant orbital rock/wreckage silhouettes giving crisp mid-depth parallax over space_sec 0!
            vec4 b1=belt_rocks(p+.19,4.2,.045,.26,t,vec3(.020,.028,.044),vec3(.38,.74,1.));
            if(b1.a>.001) c=mix(c,b1.rgb,b1.a*.58);
            vec4 b2=belt_rocks(p-.27,2.3,.098,.50,t,vec3(.018,.024,.038),vec3(.55,.84,1.));
            if(b2.a>.001) c=mix(c,b2.rgb,b2.a*.72);
        }
    }

    // Layer 6: Fast foreground space-dust micro-streaks flying past the ship!
    c+=fore_dust(p,t,air);

    // Warm sunlit star with crisp anamorphic lens flare behind the orbital plane.
    vec2 a=q-vec2(-.88,-.62);
    float d2=dot(a,a);
    float d=sqrt(d2);
    float flare=.08/(.04+d)*exp(-d*3.2);
    if(abs(a.y)<.035) flare+=.46*exp(-abs(a.y)*270.-abs(a.x)*3.2);
    c+=vec3(1.,.54,.28)*flare*(r<1. ? .15 : 1.);
    if(d2<.008 && r>=1.) c+=vec3(2.,1.75,1.45)*exp(-d2*1600.);

    if(title) c*=.34+.76*smoothstep(.12,.78,uv.x);
    else c=grade_faction(c*.36);
    c*=1.-.34*dot(uv-.5,uv-.5);
    color=vec4(c,1.);
}
