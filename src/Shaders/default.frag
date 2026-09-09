#version 460 core

in vec2  fragOffset;
in vec3  conic;
in vec2  splatCoord;
in vec3  splatColor;
in float splatOpacity;

out vec4 FragColor;

void main()
{
    float power = -0.5 * (conic.x * fragOffset.x * fragOffset.x
                        + conic.z * fragOffset.y * fragOffset.y)
                        - conic.y * fragOffset.x * fragOffset.y;

     if (power > 0.0)
        discard;
    float alpha = min(0.99, splatOpacity * exp(power));
    if (alpha < 1.0 / 255.0)
        discard;
    FragColor = vec4(splatColor, alpha);
}
