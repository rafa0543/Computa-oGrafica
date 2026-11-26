#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
uniform mat4 model, view, projection;
out vec3 normalMundo;
void main() {
    normalMundo = mat3(transpose(inverse(model))) * normal;
    gl_Position = projection * view * model * vec4(position,1.0);
}
