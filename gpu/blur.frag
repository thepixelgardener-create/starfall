#version 330 core
uniform sampler2D source;
uniform vec2 axis;
uniform bool first;
in vec2 uv;
out vec4 color;
void main(){
    vec3 c=vec3(0);
    for(int i=-4;i<=4;i++) {
        vec3 v=texture(source,uv+axis*float(i)).rgb;
        if(first) v=max(v-.12,0.);
        c+=v*exp(-.15*float(i*i))*.22;
    }
    color=vec4(c,1.);
}
