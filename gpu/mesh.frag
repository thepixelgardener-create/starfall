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
    // Razor-sharp faceted retro-3D shading (Star Fox / Outrun / Virtua aesthetic):
    // blend true triangle face normal with vertex normal for crisp chiseled polygon planes.
    vec3 fn=cross(dFdx(world),dFdy(world));
    float fl=length(fn);
    vec3 flat_n=fl>1e-5 ? fn/fl : normalize(n);
    if(dot(flat_n,n)<0.) flat_n=-flat_n;
    vec3 N=normalize(mix(normalize(n),flat_n,.72));

    vec3 light=normalize(vec3(-.68,-.88,.78));
    float ndl=max(0.,dot(N,light));
    // Subtle retro stepped/hardened metallic shading curve for crisp plane separation.
    float shade=mix(ndl,smoothstep(.08,.92,ndl),.45);
    bool is_rock=(mesh_id>=5 && mesh_id<=8) || mesh_id==19;
    bool is_boss=(mesh_id>=9 && mesh_id<=11) || mesh_id==16;
    bool is_part=(mesh_id==17 || mesh_id==18);
    float spec_pow=is_rock ? 12. : (mesh_id==0 ? 74. : (mesh_id==12 ? 84. : 56.));
    float spec_gain=is_rock ? .22 : (mesh_id==0 ? 1.65 : (mesh_id==12 ? 1.7 : 1.25));
    float spec=pow(max(0.,dot(N,normalize(light+vec3(0,0,1)))),spec_pow)*spec_gain;
    float rim=pow(1.-clamp(N.z,0.,1.),2.6);
    // High-contrast retro space lighting: deeper cool shadow, punchy warm-white key light.
    vec3 fill=vec3(.07,.09,.20)+vec3(1.48,1.26,1.18)*shade;
    fill+=max(0.,dot(N,vec3(.88,.18,.28)))*vec3(.36,.44,1.02);
    vec3 metal=surface.rgb;
    float emissive=surface.a;

    if(mesh_id==0 && surface.a<.1) {
        // Player starfighter: crisp aerospace micro-panel seams & glowing port/starboard wingtip nav strobes.
        vec2 q=vec2(abs(local.x),local.y);
        float seam=abs(fract(q.y*1.65-q.x*.75)-.5);
        float cut=abs(fract(q.x*2.6+.125)-.5);
        metal*=.74+.26*smoothstep(.003,.026,min(seam,cut));
        if(q.x>2.68 && q.y>1.35 && q.y<2.10 && local.z>.25){
            metal=local.x<0. ? vec3(1.,.20,.14) : vec3(.12,1.,1.);
            emissive+=1.45;
        }
    } else if(is_rock) {
        float stria=sin(local.x*3.7+sin(local.y*2.9)*1.4)*cos(local.z*4.1-local.x*1.8);
        float pits=sin(local.x*9.5)*sin(local.y*8.7)*sin(local.z*9.1);
        metal*=.74+.22*stria+.09*pits;
        if(mesh_id==19 && surface.a<.5){
            float vein=smoothstep(.80,.95,abs(sin(local.x*2.8+local.y*2.1)+cos(local.z*3.2)));
            metal=mix(metal,vec3(.26,.96,1.),vein*.9);
            emissive+=vein*1.65;
        }
    } else if(is_boss && surface.a<.1) {
        // Heavy armored dreadnought grid trenches + sharp specular plate edges.
        vec2 q=vec2(abs(local.x),local.y);
        float plate_x=abs(fract(q.x*.55)-.5);
        float plate_y=abs(fract(q.y*.48)-.5);
        float trench=smoothstep(.014,.052,min(plate_x,plate_y));
        metal*=.58+.42*trench;
    } else if(is_part && surface.a<.1) {
        float band=abs(fract(local.y*.95)-.5);
        metal*=.68+.32*smoothstep(.03,.08,band);
        emissive+=exp(-abs(local.z-.35)*14.)*.45;
    } else if(mesh_id!=12 && surface.a<.1) {
        vec2 q=vec2(abs(local.x),local.y);
        float seam=abs(fract(q.y*1.25)-.5);
        float rib=abs(fract(q.x*1.55)-.5);
        metal*=.70+.30*smoothstep(.014,.048,min(seam,rib));
    }

    vec3 lit=metal*(fill*clamp(.80+local.z*.24,.40,1.26)+emissive)+spec*vec3(.82,1.0,1.42);
    // Electrifying retro synthwave Fresnel rim (electric cyan on left, hot magenta/orange on right).
    vec3 rim_tint=is_part ? vec3(1.,.58,.14)
        : (mesh_id==0 ? vec3(.14,.92,1.) : mix(vec3(.12,.68,1.25),vec3(1.,.18,.52),smoothstep(-.2,.8,N.x)));
    lit+=rim*rim_tint*(is_rock ? .35 : .88);
    vec3 dynamic=vec3(0.);
    for(int i=0;i<lamp_count;i++){
        vec4 lp=lamps[i];
        vec3 delta=vec3(lp.xy-world.xy,2.-world.z);
        vec3 hue=lp.w>0.?vec3(1.,.26,.045):vec3(.045,.6,1.);
        float d2=dot(delta,delta);
        dynamic+=hue*(metal+.35)*abs(lp.w)*(.3+max(0.,dot(N,normalize(delta))))/(1.+d2*lp.z);
    }
    lit+=dynamic/(1.+dynamic*.22);
    color=vec4(lit+v_angles.z,1.);
}
