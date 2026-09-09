#version 460 core

layout(location = 0) in vec2  quadCorner;    
layout(location = 1) in vec3  splatCentroid;  
layout(location = 2) in float rawOpacity;     
layout(location = 3) in vec3  rawScale;       
layout(location = 4) in vec4  rotation;      
layout(location = 5) in vec3  colour;

uniform mat4 view;        
uniform mat4 projection;
uniform vec2 viewportSize;

out vec2  fragOffset;     
out vec3  conic;
out vec3  splatColor;
out float splatOpacity;


const float kDilation = 0.3;
const float kCutoff = 3.0;


mat3 quat_to_mat3(vec4 q) {
    // multiply by sqrt(2) to get rid of all the 2.0 factors in the matrix
    q *= 1.414214;

    float xx = q.x*q.x;
    float xy = q.x*q.y;
    float xz = q.x*q.z;
    float xw = q.x*q.w;

    float yy = q.y*q.y;
    float yz = q.y*q.z;
    float yw = q.y*q.w;

    float zz = q.z*q.z;
    float zw = q.z*q.w;

    return mat3(
        1.0 - yy - zz,
        xy + zw,
        xz - yw,
        
        xy - zw,
        1.0 - xx - zz,
        yz + xw,

        xz + yw,
        yz - xw,
        1.0 - xx - yy);
}

// Sigma = R S S^T R^T, which factors into a single squared matrix.
mat3 buildCovariance3D(vec4 q, vec3 logScale)
{
    mat3 S = mat3(exp(logScale.x), 0.0, 0.0,
                  0.0, exp(logScale.y), 0.0,
                  0.0, 0.0, exp(logScale.z));

    mat3 R = quat_to_mat3(q);
    mat3 RS = R * S;
    return RS * transpose(RS);
}

// The perspective divide has no matrix form, so it is linearised about the
// splat centre. Focal lengths in pixels fall out of the projection matrix,
// which means scroll-zoom is handled without an extra uniform.
mat3 perspectiveJacobian(vec3 viewPos)
{
    float fx = projection[0][0] * viewportSize.x * 0.5;
    float fy = projection[1][1] * viewportSize.y * 0.5;

    return mat3(fx / viewPos.z, 0.0,            0.0,
                0.0,            fy / viewPos.z, 0.0,
                -fx * viewPos.x / (viewPos.z * viewPos.z),
                -fy * viewPos.y / (viewPos.z * viewPos.z),
                0.0);
}

// Covariance transforms as a sandwich, never as a single multiply.
// Returns [[a, b], [b, c]] packed as (a, b, c).
vec3 projectCovariance2D(mat3 sigma3D, vec3 viewPos)
{
    mat3 T   = perspectiveJacobian(viewPos) * mat3(view);
    mat3 cov = T * sigma3D * transpose(T);

    return vec3(cov[0][0] + kDilation, cov[0][1], cov[1][1] + kDilation);
}

vec3 covarianceToConic(vec3 cov, float det)
{
    return vec3(cov.z, -cov.y, cov.x) / det;
}

// elliptical shape comes from the conic in the fragment shader.
float boundingRadius(vec3 cov, float det)
{
    float mid  = 0.5 * (cov.x + cov.z);
    float disc = sqrt(max(mid * mid - det, 0.1));

    return kCutoff * sqrt(mid + disc);
}

// Collapse the quad to a point outside clip space.
void cull()
{
    gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
}

void main()
{
    vec3 viewPos = (view * vec4(splatCentroid, 1.0)).xyz;

    // Behind or too near the camera, where the Jacobian blows up.
    if (viewPos.z > -0.01)
    {
        cull();
        return;
    }

    vec3 cov = projectCovariance2D(buildCovariance3D(rotation, rawScale), viewPos);

    float det = cov.x * cov.z - cov.y * cov.y;
    if (det <= 0.0)
    {
        cull();
        return;
    }

    vec2 offset = quadCorner * boundingRadius(cov, det);
    vec4 clip   = projection * vec4(viewPos, 1.0);

    gl_Position  = vec4(clip.xy / clip.w + offset / (viewportSize * 0.5), 0.0, 1.0);
    fragOffset   = offset;
    conic        = covarianceToConic(cov, det);
    splatColor   = colour;
    splatOpacity = 1.0 / (1.0 + exp(-rawOpacity));
}
