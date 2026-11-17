#version 400
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNor;
layout (location = 2) in vec2 aUv;
layout (location = 3) in vec4 aTangent;
uniform mat4 mvpMatrix;
uniform mat4 modelMatrix;
uniform mat3 normalMatrix;
out vec3 fPos;
out vec3 fNor;
out vec2 uv;
out mat3 fTBN;

void main() {
  fPos = vec3(modelMatrix * vec4(aPos, 1.0));

  vec3 N = normalize(normalMatrix * aNor);
  vec3 T = normalize(mat3(modelMatrix) * aTangent.xyz);
  T = normalize(T - dot(T, N) * N);
  vec3 B = cross(N, T) * aTangent.w;

  fNor = N;
  fTBN = mat3(T, B, N);
  uv = aUv;
  gl_Position = mvpMatrix * vec4(aPos, 1.0);
}