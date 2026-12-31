#version 450 core
in vec3 local, n, world;
in vec4 surface;
flat in vec4 v_angles;

struct GpuLamp {
    vec4 pos; // x, y, falloff, power
    vec4 rgb; // r, g, b, unused
};
layout(std430, binding = 1) readonly buffer LampBuf {
    GpuLamp lamps[];
};
layout(location = 2) uniform int lamp_count;

out vec4 color;

const vec3 KEY_LIGHT = vec3(-0.5015772, -0.6490999, 0.5753386);
const vec3 KEY_HALF = vec3(-0.2995065, -0.3875966, 0.8717899);
const vec3 FILL_DIR = vec3(0.88, 0.18, 0.28);

void main(){
    if(n.z<-.08) discard;
    int mesh_id=int(floor(v_angles.w));
    // Razor-sharp faceted retro-3D shading (Star Fox / Outrun / Virtua aesthetic):
    // blend true triangle face normal with vertex normal for crisp chiseled polygon planes.
    vec3 fn=cross(dFdx(world),dFdy(world));
    float fl=dot(fn,fn);
    vec3 vn=normalize(n);
    vec3 flat_n=fl>1e-10 ? fn*inversesqrt(fl) : vn;
    if(dot(flat_n,n)<0.) flat_n=-flat_n;
    vec3 N=normalize(mix(vn,flat_n,.72));

    float ndl=max(0.,dot(N,KEY_LIGHT));
    // Subtle retro stepped/hardened metallic shading curve for crisp plane separation.
    float shade=mix(ndl,smoothstep(.08,.92,ndl),.45);
    bool is_ship=mesh_id==0 || (mesh_id>=26 && mesh_id<=35);
    bool is_rock=(mesh_id>=5 && mesh_id<=8) || mesh_id==19;
    bool is_boss=(mesh_id>=9 && mesh_id<=11) || mesh_id==16 || mesh_id==20 || mesh_id==21;
    bool is_part=(mesh_id==17 || mesh_id==18);
    bool is_pickup=(mesh_id==12 || mesh_id==24 || mesh_id==25);
    float spec_pow=is_rock ? 12. : (is_ship ? 74. : (is_pickup ? 88. : 56.));
    float spec_gain=is_rock ? .22 : (is_ship ? 1.65 : (is_pickup ? 1.85 : 1.25));
    float ndh=max(0.,dot(N,KEY_HALF));
    float spec=ndh>.001 ? pow(ndh,spec_pow)*spec_gain : 0.;
    float rim=pow(1.-clamp(N.z,0.,1.),2.6);
    // Negative hit value renders a holographic blueprint preview for unpurchased Hangar upgrades!
    if(v_angles.z<-.05){
        float holo=-v_angles.z;
        float scan=.60+.40*sin(world.y*4.5+local.z*7.0);
        vec3 bp=surface.rgb*(.48+1.85*rim+shade*.42)*scan*holo;
        color=vec4(bp,1.);
        return;
    }
    // High-contrast retro space lighting: deeper cool shadow, punchy warm-white key light.
    vec3 fill=vec3(.07,.09,.20)+vec3(1.48,1.26,1.18)*shade+max(0.,dot(N,FILL_DIR))*vec3(.36,.44,1.02);
    vec3 metal=surface.rgb;
    float emissive=surface.a;

    if(is_ship && surface.a<.1) {
        // Player starfighter & modular upgrade hardware: aerospace micro-panel seams & wingtip strobes.
        vec2 q=vec2(abs(local.x),local.y);
        float seam=abs(fract(q.y*1.65-q.x*.75)-.5);
        float cut=abs(fract(q.x*2.6+.125)-.5);
        metal*=.74+.26*smoothstep(.003,.026,min(seam,cut));
        if(mesh_id==0 && q.x>2.32 && q.y>1.30 && q.y<1.98 && local.z>.05){
            metal=local.x<0. ? vec3(1.,.20,.14) : vec3(.12,1.,1.);
            emissive+=1.35;
        }
    } else if(is_rock) {
        float stria=sin(local.x*3.7+sin(local.y*2.9)*1.4)*cos(local.z*4.1-local.x*1.8);
        float pits=sin(local.x*9.5)*sin(local.y*8.7)*sin(local.z*9.1);
        metal*=.74+.22*stria+.09*pits;
        if(mesh_id==19 && surface.a<.1){
            float vein=smoothstep(.92,.99,abs(sin(local.x*2.6+local.y*2.0)+cos(local.z*3.0)));
            metal=mix(metal,vec3(.14,.78,1.),vein*.28);
            emissive+=vein*.22;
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
    } else if(!is_pickup && surface.a<.1) {
        vec2 q=vec2(abs(local.x),local.y);
        float seam=abs(fract(q.y*1.25)-.5);
        float rib=abs(fract(q.x*1.55)-.5);
        metal*=.70+.30*smoothstep(.014,.048,min(seam,rib));
    }

    vec3 lit=metal*(fill*clamp(.80+local.z*.24,.40,1.26)+emissive)+spec*vec3(.82,1.0,1.42);
    // Electrifying retro synthwave Fresnel rim (electric cyan on left, hot magenta/orange on right).
    vec3 rim_tint=is_part ? vec3(1.,.58,.14)
        : (is_ship ? vec3(.14,.92,1.)
        : (mesh_id==20 ? mix(vec3(.18,.94,1.15),vec3(1.,.80,.28),smoothstep(-.2,.8,N.x))
        : (mesh_id==21 ? mix(vec3(.55,.22,1.25),vec3(1.,.16,.58),smoothstep(-.2,.8,N.x))
        : mix(vec3(.12,.68,1.25),vec3(1.,.18,.52),smoothstep(-.2,.8,N.x)))));
    lit+=rim*rim_tint*(is_rock ? .35 : .88);

    // True full-spectrum RGB dynamic point lighting (NaN-safe inversesqrt, distance cull).
    if(lamp_count>0){
        vec3 light_acc=vec3(0.);
        float dz=2.-world.z;
        float dz2=dz*dz;
        for(int i=0;i<lamp_count;i++){
            vec4 lp=lamps[i].pos;
            vec2 dxy=lp.xy-world.xy;
            float d2=dot(dxy,dxy)+dz2;
            float atten=lp.w/(1.+d2*lp.z);
            if(atten>.004){
                float inv_d=inversesqrt(max(d2,1e-4));
                float nd=max(0.,(N.x*dxy.x+N.y*dxy.y+N.z*dz)*inv_d);
                light_acc+=lamps[i].rgb.rgb*(atten*(.3+nd));
            }
        }
        vec3 dynamic=(metal+.35)*light_acc;
        lit+=dynamic/(1.+dynamic*.22);
    }
    color=vec4(lit+v_angles.z,1.);
}
