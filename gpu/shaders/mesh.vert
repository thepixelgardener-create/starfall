#version 450 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec4 material;

struct GpuInstance {
    vec4 pose;   // x, y, scale, yaw
    vec4 angles; // pitch, roll, hit, mesh and, added to it, how close by it is looked at
    vec4 tint;   // r, g, b, glow
};
layout(std430, binding = 0) readonly buffer InstanceBuf {
    GpuInstance instances[];
};

layout(location = 0) uniform vec4 view; // origin and scale
layout(location = 1) uniform int base_instance;

out vec3 local, n, world;
out vec4 surface;
flat out vec4 v_angles;

void main(){
    GpuInstance inst = instances[base_instance + gl_InstanceID];
    vec4 pose = inst.pose;
    vec4 angles = inst.angles;
    vec3 a=vec3(angles.x,angles.y,pose.w), c=cos(a), s=sin(a);
    mat3 turn=mat3(c.z,s.z,0,-s.z,c.z,0,0,0,1)
             *mat3(1,0,0,0,c.x,s.x,0,-s.x,c.x)
             *mat3(c.y,0,-s.y,0,1,0,s.y,0,c.y);
    vec3 p=turn*position;
    local=position;
    // From close by, a wing that comes up looks bigger and one that goes down smaller.
    float depth=max(fract(angles.w),.016);
    world=vec3(pose.xy+p.xy*pose.z/(1.-depth*p.z),p.z*pose.z);
    // Keep destructible boss wing turrets (17) and shield/plasma pods (18) proud above the boss hull.
    if(angles.w>16.5 && angles.w<18.5) world.z+=3.6;
    n=turn*normal;
    surface=material*inst.tint;
    v_angles=angles;
    gl_Position=vec4((view.xy+view.zw*world.xy)*2.-1.,-.009*world.z,1.);
}
