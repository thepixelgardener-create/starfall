#version 330 core
uniform sampler2D hdr, cells, letters, halo;
uniform vec2 grid;
uniform vec4 box;
uniform float style, flash, dimmer, damage;
in vec2 uv;
out vec4 color;
void main() {
    vec2 p=vec2(uv.x,1.-uv.y);
    vec3 scene=texture(hdr,p).rgb;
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
    rgb+=sqrt(glow)*.33+vec3(.11,.23,.31)*flash;
    if(abs(damage)>.001){
        vec2 fringe=abs(p*2.-1.);
        vec3 hue=damage<0.?vec3(.08,.51,.76):vec3(.96,.11,.22);
        rgb+=hue*abs(damage)*smoothstep(.59,1.10,max(fringe.x,fringe.y))*.65;
    }
    if (p.x<box.x || p.x>box.z || p.y<box.y || p.y>box.w) rgb*=.27;
    color=vec4(rgb*dimmer,1.);
}
