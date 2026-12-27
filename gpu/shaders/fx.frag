#version 450 core
in vec2 uv;
flat in vec4 paint, fx;
layout(binding = 0) uniform sampler2D grain;
layout(location = 2) uniform float time;
out vec4 color;
void main() {
    float d=length(uv), age=fx.z, v=0.,hot=0.;
    int kind=int(fx.x);
    if(kind==9){ // attenuate scenery immediately behind a live enemy projectile
        color=vec4(0.,0.,0.,paint.a*(1.-smoothstep(.59,1.,d)));
        return;
    }
    if(kind==0) { // diffused light
        v=exp(-6.*d*d);
    } else if(kind==1) { // engine, from nozzle at -1 to tip at +1
        float t=uv.y*.5+.5;
        float flicker=texture(grain,vec2(uv.x*.02,t*.08-time*1.2+fx.w)).r;
        float x=abs(uv.x)*(1.7+t*2.)/(1.05-.8*t);
        v=(1.-t)*(.32+.45*flicker+exp(-x*x*10.)*1.5)*exp(-x*x);
        hot=exp(-x*x*32.)*(1.-t)*(1.-t);
    } else if(kind==2){ // tracer
        float x=abs(uv.x);
        v=exp(-12.*x*x)*(1.-smoothstep(.0,.99,abs(uv.y)));
        hot=exp(-60.*x*x)*(1.-smoothstep(.35,1.,abs(uv.y)));
    } else if(kind==3){ // plasma
        v=exp(-d*d*6.)+exp(-abs(d-.43)*16.);
        hot=1.-smoothstep(.18,.36,d);
    } else if(kind==4){ // shield
        vec2 st=uv*7./(1.14-d*d*.35);
        vec2 h=abs(fract(st)-.5);
        float grid=smoothstep(.44,.49,max(h.x,h.y));
        float a=atan(uv.y,uv.x);
        float edge=abs(d-.88);
        v=(exp(-edge*80.)*1.25+exp(-edge*19.)*.45)*(.56+.36*cos(a*6.+time*2.));
        v+=grid*smoothstep(.52,.9,d)*(1.-smoothstep(.84,.9,d))*.24;
    } else if(kind==5){ // shock front
        float r=abs(d-.86);
        v=exp(-r*82.)+.35*exp(-r*15.)+.27*exp(-abs(d-.72)*85.);
        hot=.62*exp(-r*180.);
    } else if(kind==6){ // expanding superheated gas
        vec2 st=uv*(.045-age*.023)+fx.w;
        vec2 f=texture(grain,st).rg;
        float noise=.58*f.x+.27*texture(grain,st*2.7).g+.15*texture(grain,st*7.1).r;
        float r=d+.33*(noise-.5);
        float shell=abs(r-.55);
        v=(exp(-r*r*5.)*3.+exp(-shell*16.)*1.2)*(1.-smoothstep(.7,1.,r))*noise;
        hot=exp(-r*r*7.)*(2.-age*2.);
    } else if(kind==7){ // diffraction rays
        vec2 k=abs(uv);
        v=(exp(-k.x*65.)+exp(-k.y*65.))*max(0.,1.-d)+exp(-d*d*36.);
    } else if(kind==8){ // collectible
        float r=abs(uv.x)+abs(uv.y);
        v=exp(-abs(r-.84)*32.)+.24*exp(-d*d*3.);
    }
    // Nothing may reach the edge of its quad: there it would end in a hard line.
    float fade=kind==1?smoothstep(-1.,-.92,uv.y)*(1.-smoothstep(.8,1.,abs(uv.x))):kind==2?1.:1.-smoothstep(.86,1.,d);
    v*=fade;hot*=fade;
    color=vec4(paint.a*(paint.rgb*v+hot*vec3(.74,.87,1.)),0.);
}
