#version 450 core
layout(binding = 0) uniform sampler2D hdr;
layout(binding = 1) uniform sampler2D cells;
layout(binding = 2) uniform sampler2D letters;
layout(binding = 3) uniform sampler2D halo;
layout(binding = 4) uniform sampler2D warp_grid;

layout(location = 0) uniform vec2 grid;
layout(location = 1) uniform vec4 box;
layout(location = 2) uniform vec4 params; // style, flash, dimmer, damage

in vec2 uv;
out vec4 color;

void main() {
    float style=params.x, flash=params.y, dimmer=params.z, damage=params.w;
    vec2 p=vec2(uv.x,1.-uv.y);
    // Subtle radial chromatic aberration on heavy hull damage or bomb blasts.
    float ab=max(flash*.0042,max(0.,damage)*.0052);
    vec3 scene;
    if(ab>.0004){
        vec2 dir=(p-.5)*ab;
        scene=vec3(texture(hdr,p+dir).r,texture(hdr,p).g,texture(hdr,p-dir).b);
    } else {
        scene=texture(hdr,p).rgb;
    }
    vec3 glow=texture(halo,p).rgb;
    vec3 base=sqrt(scene/(.96+.49*scene));
    vec3 rgb=base;
    if(style!=1.){
        vec4 cell=texture(cells,p);
        float ch=floor(cell.w*255.+.5);
        vec2 xy=fract(p*grid)*vec2(6.,9.);
        float ink=texelFetch(letters,ivec2(int(ch)*6+int(xy.x),int(xy.y)),0).r;
        vec3 type=cell.rgb*(.32+ink*1.03);
        float w=style==2.? .91 : .18+.30*smoothstep(.08,.51,max(cell.r,max(cell.g,cell.b)));
        rgb=mix(base,type,w);
    }
    rgb+=sqrt(glow)*.35+vec3(.11,.23,.31)*flash;
    // Crisp, tasteful retro CRT arcade phosphor scanlines (subtle 7% modulation).
    float scan=1.-.07*step(1.,mod(floor(gl_FragCoord.y*.5),2.));
    rgb*=scan;
    if(abs(damage)>.001){
        vec2 fringe=abs(p*2.-1.);
        vec3 hue=damage<0.?vec3(.08,.51,.76):vec3(.96,.11,.22);
        rgb+=hue*abs(damage)*smoothstep(.59,1.10,max(fringe.x,fringe.y))*.65;
    }
    // Sleek dimmed side wings framing the vertical arcade corridor.
    if (p.x<box.x || p.x>box.z || p.y<box.y || p.y>box.w) rgb*=.32;
    color=vec4(rgb*dimmer,1.);
}
