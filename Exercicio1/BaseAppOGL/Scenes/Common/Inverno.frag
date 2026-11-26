#version 330 core
in vec3 normalMundo;
uniform vec3 cor;
out vec4 FragColor;
void main() {
    vec3 luz = normalize(vec3(-0.35,0.85,0.5));
    float difusa = max(dot(normalize(normalMundo),luz),0.0);
    FragColor = vec4(cor * (0.42 + 0.58*difusa),1.0);
}
