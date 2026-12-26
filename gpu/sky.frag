#version 330 core
in vec2 uv;
uniform sampler2D grain;
uniform float course;
uniform vec4 scene; // time, aspect, sector, title
uniform vec2 flight; // surge, ship pan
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
    vec2 q=p+vec2(flight.y*.017,-.008*t);
    float dust=fbm(q*3.1);
    float gas=fbm(q*6.+dust*3.5);
    float band=q.x*.36+p.y-.13+.20*sin(q.x*4.+t*.05)+.75*(dust-.45);
    float clouds=exp(-abs(band)*4.5);
    float layer=smoothstep(.23,.87,gas)*(.12+clouds);
    float streak=fbm((q+vec2(0.,gas*.156))*vec2(5.,26.));
    return vec3(.0018,.003,.012)+violet*(layer*layer*.39+smoothstep(.45,.9,dust)*.046)
          +blue*layer*pow(streak,4.)*2.25;
}
vec3 star(vec2 p,float scale,float t,float k){
    p.y-=t*(.014+.004*k);
    vec2 v=p*scale;
    vec2 cell=floor(v);
    vec3 rnd=texture(grain,(cell+.5)/256.).rgb;
    vec2 s=fract(v)-.22-rnd.xy*.56;
    s.y/=1.+flight.x*7.;
    float r=dot(s,s)*(.74+.7*rnd.y);
    float l=smoothstep(.67,1.,rnd.b);
    return mix(vec3(.23,.58,1.),vec3(1.,.81,.58),rnd.x)*l*
       (.66+.33*sin(t*1.9+rnd.x*226.))*(.48*exp(-r*620.)+1.6*exp(-r*1900.)+.044*exp(-r*80.));
}
void main() {
    float t=scene.x, aspect=scene.y;
    bool title=scene.w>.5;
    int sector=int(scene.z)%3;
    vec2 p=(uv-.5)*vec2(aspect,1.);
    vec3 violet=sector==0?vec3(.44,.065,1.):sector==1?vec3(.82,.044,.18):vec3(.02,.53,.74);
    vec3 blue=sector==0?vec3(.035,.48,1.):sector==1?vec3(1.,.32,.08):vec3(.13,.88,.42);
    vec3 c=sky(p,violet,blue,t);
    c+=star(p,28.,t,1.)+star(p+.2,56.,t,3.)*.45+star(p-.4,13.,t,6.);
    // The local sun lights the terminator and the top side of an inclined ring.
    float scroll=title ? 0. : -.34+course*.62;
    vec2 center=title ? vec2(aspect*.388,.015) : vec2(aspect*(sector==1?-.345:.342),scroll);
    float radius=title ? .493 : (sector==2 ? .42 : .354);
    vec2 q=(p-center+vec2(.026*flight.y,0.))/radius;
    float r=length(q);
    vec3 sun=normalize(vec3(-.74,-.64,-.32));
    float side=max(0.,dot(q/max(.001,r),sun.xy));
    vec3 air=mix(blue,vec3(.52,.72,1.),.26);
    vec2 k=mat2(.91,.414,-.414,.91)*q;
    float rr=length(k*vec2(1.,4.8));
    float rings=smoothstep(1.165,1.21,rr)*(1.-smoothstep(1.64,1.71,rr));
    rings*=.32+noise(vec2(rr*195.,22.))*.54-.3*smoothstep(.0,.034,abs(rr-1.42));
    rings+=.65*exp(-abs(rr-1.77)*190.)+.48*exp(-abs(rr-1.14)*145.);
    if(sector==2){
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
        c+=blue*vec3(.44,.9,1.)*exp(-r*r*42.)*.54;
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
        if(sector==1){
            // Dark crust with slowly breaking seams of magma.
            float lava=fbm(10.*n.xy+warp*3.+n.z+.033*t);
            float cracks=abs(lava-.46);
            c*=.53;
            c+=vec3(.91,.095,.013)*(.035+.23*exp(-cracks*67.)+.17*pow(r,11.));
        }
    } else {
        c+=air*side*side*(.56*exp(-(r-1.)*47.)+.14*exp(-(r-1.)*6.));
    }
    if(sector==1 && r>=1.){
        float arc=fbm(q*5.+t*.06);
        c+=vec3(.84,.152,.02)*exp(-(r-1.)*16.)*arc*.44;
    }
    if((r>=1. || k.y>0.) && sector!=1)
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
