#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aTex;
layout(location=3) in vec3 aTangent;
out VS_OUT{ vec3 FragPos; vec2 TexCoord; mat3 TBN; } vs_out;
uniform mat4 model; uniform mat4 view; uniform mat4 proj;
void main(){
    vec3 T = normalize(mat3(model)*aTangent);
    vec3 N = normalize(mat3(model)*aNormal);
    vec3 B = cross(N,T);
    vs_out.TBN = mat3(T,B,N);
    vec4 worldPos = model*vec4(aPos,1.0);
    vs_out.FragPos = worldPos.xyz;
    vs_out.TexCoord = aTex;
    gl_Position = proj*view*worldPos;
}