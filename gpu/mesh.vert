#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 material;
uniform vec4 view; // origin and scale
uniform vec4 pose;
uniform vec4 angles;
uniform vec4 tint;
out vec3 local, n, world;
out vec4 surface;
void main(){
    vec3 a=vec3(angles.x,angles.y,pose.w), c=cos(a), s=sin(a);
    mat3 turn=mat3(c.z,s.z,0,-s.z,c.z,0,0,0,1)
             *mat3(1,0,0,0,c.x,s.x,0,-s.x,c.x)
             *mat3(c.y,0,-s.y,0,1,0,s.y,0,c.y);
    vec3 p=turn*position;
    local=position;
    world=vec3(pose.xy+p.xy*pose.z/(1.-.016*p.z),p.z*pose.z);
    n=turn*normal;
    surface=material*tint;
    gl_Position=vec4((view.xy+view.zw*world.xy)*2.-1.,-.009*world.z,1.);
}
