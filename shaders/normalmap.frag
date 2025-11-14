#version 330 core
in VS_OUT{ vec3 FragPos; vec2 TexCoord; mat3 TBN; } fs_in;
out vec4 FragColor;
uniform sampler2D diffuseMap;
uniform sampler2D normalMap;
uniform vec3 lightPos;
uniform vec3 viewPos;
void main(){
    vec3 albedo = texture(diffuseMap,fs_in.TexCoord).rgb;
    vec3 n = texture(normalMap,fs_in.TexCoord).rgb;
    n = normalize(n*2.0-1.0);
    n = normalize(fs_in.TBN*n);
    vec3 L = normalize(lightPos-fs_in.FragPos);
    vec3 V = normalize(viewPos-fs_in.FragPos);
    vec3 H = normalize(L+V);
    float diff = max(dot(n,L),0.0);
    float spec = pow(max(dot(n,H),0.0),32.0);
    vec3 ambient = 0.12*albedo;
    vec3 diffuse = diff*albedo;
    vec3 specular = spec*vec3(1.0);
    FragColor = vec4(ambient+diffuse+specular,1.0);
}