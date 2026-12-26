#version 450 core
struct GpuParticle {
    vec4 box;
    vec4 ink;
    vec4 params;
};
layout(std430, binding = 0) readonly buffer ParticleBuf {
    GpuParticle particles[];
};

layout(location = 0) uniform vec4 view;
layout(location = 1) uniform int base_particle;

out vec2 uv;
flat out vec4 paint, fx;

void main(){
    GpuParticle pt = particles[base_particle + gl_InstanceID];
    uv=vec2(gl_VertexID%2,gl_VertexID/2)*2.-1.;
    float c=cos(pt.params.y),s=sin(pt.params.y);
    vec2 p=pt.box.xy+mat2(c,s,-s,c)*(uv*pt.box.zw);
    gl_Position=vec4((view.xy+p*view.zw)*2.-1.,0.,1.);
    paint=pt.ink;
    fx=pt.params;
}
