#version 330 core
in vec3 local,n,world;
in vec4 surface;
uniform vec4 angles;
uniform vec4 lamps[8];  // hot flashes in world space
uniform int count;
out vec4 color;
void main(){
    if(n.z<-.08) discard;
    vec3 light=normalize(vec3(-.72,-.9,.76));
    float ndl=max(0.,dot(n,light));
    float spec=pow(max(0.,dot(n,normalize(light+vec3(0,0,1)))),40.);
    float rim=pow(1.-clamp(n.z,0.,1.),2.);
    vec3 fill=vec3(.11,.14,.26)+vec3(1.34,1.15,1.07)*ndl;
    fill+=max(0.,dot(n,vec3(.86,.2,.3)))*vec3(.31,.41,.88);
    vec3 metal=surface.rgb;
    // Inlaid panels and running lights on the interceptor.
    if(angles.w<.5 && surface.a<.1) {
        vec2 q=vec2(abs(local.x),local.y);
        float seam=abs(fract(q.y*1.6-q.x*.8)-.5);
        float cut=abs(fract(q.x*2.7+.125)-.5);
        metal*=.70+.30*smoothstep(.002,.026,min(seam,cut));
        if(q.x<.59 && q.y>-.11 && q.y<1.6 && mod(q.y,.37)<.15) metal*=vec3(.11,.38,.55);
        if(q.x>.24 && q.x<.33 && q.y<-1.2) metal*=vec3(.06,.68,.94);
        if(q.x>1.82 && q.y>1.28 && q.y<1.53) metal=vec3(.05,.46,.74);
        if(q.x>2.25 && q.y<.34) metal=vec3(1.,.50,.08);
    }
    vec3 lit=metal*(fill*clamp(.83+local.z*.20,.44,1.2)+surface.a)+spec*vec3(.75,.95,1.3);
    lit+=rim*mix(vec3(.13,.5,1.1),vec3(1.,.24,.15),smoothstep(.0,.8,n.x))*.63;
    for(int i=0;i<count;i++){
        vec3 delta=vec3(lamps[i].xy-world.xy,2.-world.z);
        vec3 hue=lamps[i].w>0.?vec3(1.,.26,.045):vec3(.045,.6,1.);
        float d2=dot(delta,delta);
        lit+=hue*(metal+.35)*abs(lamps[i].w)*(.3+max(0.,dot(n,normalize(delta))))/(1.+d2*lamps[i].z);
    }
    color=vec4(lit+angles.z,1.);
}
