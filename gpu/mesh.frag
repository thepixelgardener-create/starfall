#version 450 core
in vec3 local, n, world;
in vec4 surface;
flat in vec4 v_angles;

layout(std430, binding = 1) readonly buffer LampBuf {
    vec4 lamps[]; // x, y, falloff, signed intensity
};
layout(location = 2) uniform int lamp_count;

out vec4 color;

void main(){
    if(n.z<-.08) discard;
    int mesh_id=int(v_angles.w+.5);
    vec3 light=normalize(vec3(-.72,-.9,.76));
    float ndl=max(0.,dot(n,light));
    bool is_rock=(mesh_id>=5 && mesh_id<=8) || mesh_id==19;
    bool is_boss=(mesh_id>=9 && mesh_id<=11) || mesh_id==16;
    bool is_part=(mesh_id==17 || mesh_id==18);
    float spec_pow=is_rock ? 10. : (mesh_id==12 ? 72. : 44.);
    float spec_gain=is_rock ? .24 : (mesh_id==12 ? 1.55 : 1.0);
    float spec=pow(max(0.,dot(n,normalize(light+vec3(0,0,1)))),spec_pow)*spec_gain;
    float rim=pow(1.-clamp(n.z,0.,1.),2.1);
    vec3 fill=vec3(.11,.14,.26)+vec3(1.36,1.17,1.09)*ndl;
    fill+=max(0.,dot(n,vec3(.86,.2,.3)))*vec3(.31,.41,.88);
    vec3 metal=surface.rgb;
    float emissive=surface.a;

    if(mesh_id==0 && surface.a<.1) {
        // Player interceptor: inlaid hull plating, canopy frame, and wingtip nav beacons.
        vec2 q=vec2(abs(local.x),local.y);
        float seam=abs(fract(q.y*1.6-q.x*.8)-.5);
        float cut=abs(fract(q.x*2.7+.125)-.5);
        metal*=.68+.32*smoothstep(.002,.028,min(seam,cut));
        if(q.x<.59 && q.y>-.11 && q.y<1.6 && mod(q.y,.37)<.15) metal*=vec3(.11,.38,.55);
        if(q.x>.24 && q.x<.33 && q.y<-1.2) metal*=vec3(.06,.68,.94);
        if(q.x>1.82 && q.y>1.28 && q.y<1.53) metal=vec3(.05,.46,.74);
        if(q.x>2.25 && q.y<.34){
            // Port red / starboard cyan wingtip running beacons.
            metal=local.x<0. ? vec3(1.,.32,.14) : vec3(.14,.92,1.);
            emissive+=.85;
        }
    } else if(is_rock) {
        // Craggy mineral striations & micro-pitting for asteroids.
        float stria=sin(local.x*3.7+sin(local.y*2.9)*1.4)*cos(local.z*4.1-local.x*1.8);
        float pits=sin(local.x*9.5)*sin(local.y*8.7)*sin(local.z*9.1);
        metal*=.76+.20*stria+.09*pits;
        if(mesh_id==19 && surface.a<.5){
            // Glowing crystal mineral veins in rare ore asteroids.
            float vein=smoothstep(.82,.96,abs(sin(local.x*2.8+local.y*2.1)+cos(local.z*3.2)));
            metal=mix(metal,vec3(.35,.95,1.),vein*.85);
            emissive+=vein*1.4;
        }
    } else if(is_boss && surface.a<.1) {
        // Heavy dreadnought battleship armor grids & deck rib lines.
        vec2 q=vec2(abs(local.x),local.y);
        float plate_x=abs(fract(q.x*.55)-.5);
        float plate_y=abs(fract(q.y*.48)-.5);
        float trench=smoothstep(.015,.055,min(plate_x,plate_y));
        metal*=.64+.36*trench;
        float rivet=smoothstep(.42,.49,max(plate_x,plate_y));
        metal*=1.-rivet*.18;
    } else if(is_part && surface.a<.1) {
        // Destructible boss hardpoint: clear metallic panel bands + subtle glowing target seam.
        float band=abs(fract(local.y*.95)-.5);
        metal*=.72+.28*smoothstep(.03,.08,band);
        float glow_line=exp(-abs(local.z-.35)*16.);
        emissive+=glow_line*.35;
    } else if(mesh_id!=12 && surface.a<.1) {
        // Enemy fighters, cruisers, and turrets: crisp aerospace hull seams.
        vec2 q=vec2(abs(local.x),local.y);
        float seam=abs(fract(q.y*1.25)-.5);
        float rib=abs(fract(q.x*1.55)-.5);
        metal*=.74+.26*smoothstep(.015,.05,min(seam,rib));
    }

    vec3 lit=metal*(fill*clamp(.83+local.z*.20,.44,1.22)+emissive)+spec*vec3(.75,.95,1.3);
    vec3 rim_tint=is_part ? vec3(1.,.55,.18) : mix(vec3(.13,.5,1.1),vec3(1.,.24,.15),smoothstep(.0,.8,n.x));
    lit+=rim*rim_tint*(is_rock ? .36 : .66);
    vec3 dynamic=vec3(0.);
    for(int i=0;i<lamp_count;i++){
        vec4 lp=lamps[i];
        vec3 delta=vec3(lp.xy-world.xy,2.-world.z);
        vec3 hue=lp.w>0.?vec3(1.,.26,.045):vec3(.045,.6,1.);
        float d2=dot(delta,delta);
        dynamic+=hue*(metal+.35)*abs(lp.w)*(.3+max(0.,dot(n,normalize(delta))))/(1.+d2*lp.z);
    }
    // Softly compress dense multi-lamp light so 64 simultaneous flashes never blow out detail.
    lit+=dynamic/(1.+dynamic*.22);
    color=vec4(lit+v_angles.z,1.);
}
