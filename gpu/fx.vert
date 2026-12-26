#version 330 core
layout(location=0) in vec4 box;
layout(location=1) in vec4 ink;
layout(location=2) in vec4 params;
uniform vec4 view;
out vec2 uv;
flat out vec4 paint,fx;
void main(){
    uv=vec2(gl_VertexID%2,gl_VertexID/2)*2.-1.;
    float c=cos(params.y),s=sin(params.y);
    vec2 p=box.xy+mat2(c,s,-s,c)*(uv*box.zw);
    gl_Position=vec4((view.xy+p*view.zw)*2.-1.,0.,1.);
    paint=ink;
    fx=params;
}
