#version 330 core
// One invocation per character. The same 2x4 coverage lookup as the terminal.
uniform sampler2D hdr, strokes;
uniform vec2 grid;
in vec2 uv;
out vec4 cell;
void main(){
    vec3 sum=vec3(0), peak=vec3(0);
    float samples[8];
    float lo=8.,hi=0.;
    for(int i=0;i<8;i++){
        vec2 delta=vec2((float(i%2)-.5)*.5,(float(i/2)-1.5)*.25);
        vec3 c=texture(hdr,uv+delta/grid).rgb;
        float l=max(max(c.r,c.g),c.b);
        lo=min(lo,l);
        hi=max(hi,l);
        samples[i]=l; sum+=c; peak=max(peak,c);
    }
    int pattern=0;
    for(int j=0;j<8;j++){
        int v=int(clamp((samples[j]-lo)*3./max(.009,hi-lo)+.5,0.,3.));
        pattern|=v<<(2*j);
    }
    float glyph=texelFetch(strokes,ivec2(pattern&255,pattern>>8),0).r;
    if(hi-lo<max(.006,hi*.36)){
        // A little fixed, spatial dithering breaks up contour lines without
        // changing which glyph an unchanged cell gets between frames.
        float dither=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.00584))));
        int density[10]=int[](32,46,58,59,43,120,88,79,35,64);
        glyph=float(density[clamp(int(9.4*sqrt(hi)+dither-.35),0,9)])/255.;
    }
    cell=vec4(sqrt(clamp(sum*.083+peak*.34,0.,1.)),glyph);
}
