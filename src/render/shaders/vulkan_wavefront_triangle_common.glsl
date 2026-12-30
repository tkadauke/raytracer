const uint leafNodeFlag = 1u;
const uint triangleKind = 1u;
const uint sphereKind = 2u;
const uint planeKind = 3u;
const uint rectangleKind = 4u;
const uint diskKind = 5u;
const uint openCylinderKind = 6u;
const uint torusKind = 7u;
const float kernelEpsilon = 1.1920928955078125e-7;

layout(local_size_x = 1, local_size_y = 1, local_size_z = 1) in;

struct Bounds {
  vec4 minimum;
  vec4 maximum;
};

struct BvhNode {
  Bounds bounds;
  uint leftOrFirstPrimitive;
  uint primitiveCount;
  uint flags;
  uint reserved;
};

struct PrimitiveRecord {
  Bounds bounds;
  uint kind;
  uint material;
  uint object;
  uint transform;
  uint payloadOffset;
  uint payloadCount;
  uint reserved0;
  uint reserved1;
};

struct TrianglePayload {
  vec4 point0;
  vec4 point1;
  vec4 point2;
  vec4 normal0;
  vec4 normal1;
  vec4 normal2;
  vec4 uv0;
  vec4 uv1;
  vec4 uv2;
  vec4 minimumHitDistance;
};

struct SpherePayload {
  vec4 centerRadius;
};

struct PlanePayload {
  vec4 normalDistance;
};

struct RectanglePayload {
  vec4 corner;
  vec4 leg1;
  vec4 leg2;
  vec4 normal;
};

struct DiskPayload {
  vec4 centerRadius;
  vec4 normalMinimumHitDistance;
};

struct OpenCylinderPayload {
  vec4 radiusHalfHeight;
};

struct TorusPayload {
  vec4 sweptTubeRadius;
};

struct TransformPayload {
  vec4 pointMatrix0;
  vec4 pointMatrix1;
  vec4 pointMatrix2;
  vec4 pointMatrix3;
  vec4 normalMatrix0;
  vec4 normalMatrix1;
  vec4 normalMatrix2;
  vec4 normalMatrix3;
  vec4 inversePointMatrix0;
  vec4 inversePointMatrix1;
  vec4 inversePointMatrix2;
  vec4 inversePointMatrix3;
  vec4 inverseDirectionMatrix0;
  vec4 inverseDirectionMatrix1;
  vec4 inverseDirectionMatrix2;
  vec4 inverseDirectionMatrix3;
  vec4 motionDelta;
};

struct RayRecord {
  vec4 origin;
  vec4 direction;
  float minDistance;
  float maxDistance;
  float timeSample;
  uint flags;
  uint rayIndex;
  uint reserved0;
  uint reserved1;
  uint reserved2;
};

layout(std430, binding = 0) readonly buffer BvhBuffer {
  BvhNode bvh[];
};

layout(std430, binding = 1) readonly buffer PrimitiveBuffer {
  PrimitiveRecord primitives[];
};

layout(std430, binding = 2) readonly buffer TriangleBuffer {
  TrianglePayload triangles[];
};

layout(std430, binding = 3) readonly buffer SphereBuffer {
  SpherePayload spheres[];
};

layout(std430, binding = 4) readonly buffer PlaneBuffer {
  PlanePayload planes[];
};

layout(std430, binding = 5) readonly buffer RectangleBuffer {
  RectanglePayload rectangles[];
};

layout(std430, binding = 6) readonly buffer DiskBuffer {
  DiskPayload disks[];
};

layout(std430, binding = 7) readonly buffer OpenCylinderBuffer {
  OpenCylinderPayload openCylinders[];
};

layout(std430, binding = 8) readonly buffer TorusBuffer {
  TorusPayload tori[];
};

layout(std430, binding = 9) readonly buffer TransformBuffer {
  TransformPayload transforms[];
};

layout(std430, binding = 10) readonly buffer RayBuffer {
  RayRecord rays[];
};

layout(std430, binding = 12) readonly buffer CountBuffer {
  uvec4 counts0;
  uvec4 counts1;
  uvec4 counts2;
};

float positiveInfinity() {
  return uintBitsToFloat(0x7f800000u);
}

float boundsEntryDistance(Bounds bounds, RayRecord ray, float maxHitDistance) {
  float enter = ray.minDistance;
  float exit = min(ray.maxDistance, maxHitDistance);
  if (exit < enter) {
    return positiveInfinity();
  }

  for (uint axis = 0u; axis != 3u; ++axis) {
    const float origin = ray.origin[axis];
    const float direction = ray.direction[axis];
    const float minimum = bounds.minimum[axis];
    const float maximum = bounds.maximum[axis];
    if (abs(direction) <= kernelEpsilon) {
      if (origin < minimum || origin > maximum) {
        return positiveInfinity();
      }
      continue;
    }

    const float inverseDirection = 1.0 / direction;
    float nearDistance = (minimum - origin) * inverseDirection;
    float farDistance = (maximum - origin) * inverseDirection;
    if (nearDistance > farDistance) {
      const float temporary = nearDistance;
      nearDistance = farDistance;
      farDistance = temporary;
    }

    enter = max(enter, nearDistance);
    exit = min(exit, farDistance);
    if (exit < enter) {
      return positiveInfinity();
    }
  }
  return enter;
}

bool boundsIntersect(Bounds bounds, RayRecord ray, float maxHitDistance) {
  return boundsEntryDistance(bounds, ray, maxHitDistance) < positiveInfinity();
}

vec4 transformPoint(vec4 row0, vec4 row1, vec4 row2, vec4 row3, vec4 point) {
  return vec4(dot(row0, point), dot(row1, point), dot(row2, point), dot(row3, point));
}

vec4 transformDirection(vec4 row0, vec4 row1, vec4 row2, vec4 direction) {
  return vec4(dot(row0.xyz, direction.xyz), dot(row1.xyz, direction.xyz),
              dot(row2.xyz, direction.xyz), 0.0);
}

RayRecord transformRay(RayRecord ray, TransformPayload transform) {
  RayRecord result = ray;
  const vec4 shiftedOrigin =
    vec4(ray.origin.xyz - transform.motionDelta.xyz * ray.timeSample, ray.origin.w);
  result.origin =
    transformPoint(transform.inversePointMatrix0, transform.inversePointMatrix1,
                   transform.inversePointMatrix2, transform.inversePointMatrix3, shiftedOrigin);
  result.direction =
    transformDirection(transform.inverseDirectionMatrix0, transform.inverseDirectionMatrix1,
                       transform.inverseDirectionMatrix2, ray.direction);
  return result;
}

bool almostZero(float value) {
  return abs(value) <= kernelEpsilon * 10.0;
}

float cubeRoot(float value) {
  return value < 0.0 ? -pow(-value, 1.0 / 3.0) : pow(value, 1.0 / 3.0);
}

uint solveQuadric(float a, float b, float c, out float roots[4]) {
  if (almostZero(a)) {
    if (almostZero(b)) {
      return 0u;
    }
    roots[0] = -c / b;
    return 1u;
  }

  const float determinant = b * b - 4.0 * a * c;
  if (almostZero(determinant)) {
    roots[0] = -b / (2.0 * a);
    return 1u;
  }
  if (determinant > 0.0) {
    const float determinantRoot = sqrt(determinant);
    roots[0] = (-determinantRoot - b) / (2.0 * a);
    roots[1] = (determinantRoot - b) / (2.0 * a);
    return 2u;
  }
  return 0u;
}

uint solveCubic(float a, float b, float c, float d, out float roots[4]) {
  if (almostZero(a)) {
    return solveQuadric(b, c, d, roots);
  }

  const float normA = b / a;
  const float normB = c / a;
  const float normC = d / a;
  const float normASquared = normA * normA;
  const float p = (-(1.0 / 3.0) * normASquared + normB) / 3.0;
  const float q = (2.0 / 27.0 * normA * normASquared - (1.0 / 3.0) * normA * normB + normC) / 2.0;
  const float pCube = p * p * p;
  const float determinant = q * q + pCube;
  uint count = 0u;

  if (almostZero(determinant)) {
    if (almostZero(q)) {
      roots[0] = 0.0;
      count = 1u;
    } else {
      const float root = cubeRoot(-q);
      roots[0] = 2.0 * root;
      roots[1] = -root;
      count = 2u;
    }
  } else if (determinant < 0.0) {
    const float pi = 3.14159265358979323846;
    const float phi = acos(clamp(-q / sqrt(-pCube), -1.0, 1.0)) / 3.0;
    const float t = 2.0 * sqrt(-p);
    roots[0] = t * cos(phi);
    roots[1] = -t * cos(phi + pi / 3.0);
    roots[2] = -t * cos(phi - pi / 3.0);
    count = 3u;
  } else {
    const float determinantRoot = sqrt(determinant);
    roots[0] = cubeRoot(determinantRoot - q) - cubeRoot(determinantRoot + q);
    count = 1u;
  }

  const float sub = normA / 3.0;
  for (uint index = 0u; index != count; ++index) {
    roots[index] -= sub;
  }
  return count;
}

uint solveQuartic(float a, float b, float c, float d, float e, out float roots[4]) {
  if (almostZero(a)) {
    return solveCubic(b, c, d, e, roots);
  }

  const float normA = b / a;
  const float normB = c / a;
  const float normC = d / a;
  const float normD = e / a;
  const float normASquared = normA * normA;
  const float p = -3.0 / 8.0 * normASquared + normB;
  const float q = 1.0 / 8.0 * normASquared * normA - 0.5 * normA * normB + normC;
  const float r = -3.0 / 256.0 * normASquared * normASquared + 1.0 / 16.0 * normASquared * normB -
                  0.25 * normA * normC + normD;
  uint count = 0u;

  if (almostZero(r)) {
    float cubicRoots[4];
    const uint cubicCount = solveCubic(1.0, 0.0, p, q, cubicRoots);
    for (uint index = 0u; index != cubicCount; ++index) {
      roots[count++] = cubicRoots[index];
    }
  } else {
    float cubicRoots[4];
    const uint cubicCount = solveCubic(1.0, -0.5 * p, -r, 0.5 * r * p - 0.125 * q * q, cubicRoots);
    if (cubicCount == 0u) {
      return 0u;
    }

    const float z = cubicRoots[0];
    float u = z * z - r;
    float v = 2.0 * z - p;
    const float uTol = kernelEpsilon * 16.0 * (1.0 + abs(z * z) + abs(r));
    const float vTol = kernelEpsilon * 16.0 * (1.0 + abs(2.0 * z) + abs(p));
    if (u < -uTol || v < -vTol) {
      return 0u;
    }

    u = u <= 0.0 ? 0.0 : sqrt(u);
    v = v <= 0.0 ? 0.0 : sqrt(v);

    float quadRoots[4];
    uint quadCount = solveQuadric(1.0, q < 0.0 ? -v : v, z - u, quadRoots);
    for (uint index = 0u; index != quadCount; ++index) {
      roots[count++] = quadRoots[index];
    }
    quadCount = solveQuadric(1.0, q < 0.0 ? v : -v, z + u, quadRoots);
    for (uint index = 0u; index != quadCount; ++index) {
      roots[count++] = quadRoots[index];
    }
  }

  const float sub = 0.25 * normA;
  for (uint index = 0u; index != count; ++index) {
    roots[index] -= sub;
  }
  for (uint i = 1u; i < count; ++i) {
    const float value = roots[i];
    uint j = i;
    while (j > 0u && roots[j - 1u] > value) {
      roots[j] = roots[j - 1u];
      --j;
    }
    roots[j] = value;
  }
  return count;
}
