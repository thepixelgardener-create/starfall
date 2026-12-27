#version 450 core
layout(binding = 0) uniform sampler2D hdr;
layout(binding = 1) uniform sampler2D cells;
layout(binding = 2) uniform sampler2D letters;
layout(binding = 3) uniform sampler2D halo;

layout(location = 0) uniform vec2 grid;
layout(location = 1) uniform vec4 box;
layout(location = 2) uniform vec4 params; // style (0..4), flash, dimmer, damage
layout(location = 3) uniform vec2 alert;  // x = boss alarm pulse, y = critical hull pulse
layout(location = 4) uniform vec2 inv_hdr;
layout(location = 5) uniform float calm;

in vec2 uv;
out vec4 color;

void main() {
    int st=int(params.x+.5);
    float flash=params.y, dimmer=params.z, damage=params.w;
    vec2 p=vec2(uv.x,1.-uv.y);
    bool in_box=!(p.x<box.x || p.x>box.z || p.y<box.y || p.y>box.w);
    // Subtle radial chromatic aberration on heavy hull damage or bomb blasts (disabled in reduced motion).
    float ab=calm>.5 ? 0. : max(flash*.0042,max(0.,damage)*.0052);
    vec3 scene;
    if(ab>.0004){
        vec2 dir=(p-.5)*ab;
        scene=vec3(texture(hdr,p+dir).r,texture(hdr,p).g,texture(hdr,p-dir).b);
    } else {
        scene=texture(hdr,p).rgb;
    }
    // Style 2 (ULTRA 3D): crisp micro-sharpening inside the active playfield (title sets full-screen box).
    if(st==2 && in_box){
        vec3 blur=.25*(texture(hdr,p+vec2(inv_hdr.x,0.)).rgb+texture(hdr,p-vec2(inv_hdr.x,0.)).rgb
                      +texture(hdr,p+vec2(0.,inv_hdr.y)).rgb+texture(hdr,p-vec2(0.,inv_hdr.y)).rgb);
        scene=max(scene+(scene-blur)*.42,vec3(0.));
    }
    vec3 glow=texture(halo,p).rgb;
    vec3 base=sqrt(scene/(.96+.49*scene));
    vec3 rgb=base;
    if(st!=1 && st!=2){
        vec4 cell=texture(cells,p);
        int ch=int(cell.w*255.+.5);
        vec2 xy=fract(p*grid)*vec2(6.,9.);
        float ink=texelFetch(letters,ivec2(ch*6+int(xy.x),int(xy.y)),0).r;
        vec3 type=cell.rgb*(st==4 ? (.20+ink*1.22) : (.32+ink*1.03));
        float w=st==4 ? .94 : st==3 ? .91 : .18+.30*smoothstep(.08,.51,max(cell.r,max(cell.g,cell.b)));
        rgb=mix(base,type,w);
    }
    rgb+=sqrt(glow)*(st==2 ? .39 : st==4 ? .28 : .35)+vec3(.11,.23,.31)*flash;
    // Retro CRT arcade phosphor scanlines scaled by quality tier.
    float scan;
    if(st==4){
        scan=1.-.18*step(1.,mod(floor(gl_FragCoord.y*(1./3.)),2.));
    } else {
        float scan_amp=st==2 ? .035 : .07;
        scan=((int(gl_FragCoord.y)&2)!=0) ? (1.-scan_amp) : 1.;
    }
    rgb*=scan;
    if(abs(damage)>.001){
        vec2 fringe=abs(p*2.-1.);
        vec3 hue=damage<0.?vec3(.08,.62,.95):vec3(.98,.12,.22);
        rgb+=hue*abs(damage)*smoothstep(.54,1.08,max(fringe.x,fringe.y))*.82;
    }
    // Classical red-alert perimeter strobe during boss arrival & subtle crimson heartbeat on critical hull.
    if(alert.x>.001 || alert.y>.001){
        vec2 fringe=abs(p*2.-1.);
        float edge=smoothstep(.62,1.06,max(fringe.x,fringe.y));
        rgb+=vec3(1.,.10,.18)*edge*(alert.x*.42+alert.y*.28);
    }
    // Sleek dimmed side wings framing the vertical arcade corridor.
    if (!in_box) rgb*=.32;
    color=vec4(rgb*dimmer,1.);
}
