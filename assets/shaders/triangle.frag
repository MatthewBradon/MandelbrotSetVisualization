#version 410 core
in vec2 vPos;                // from vertex shader, -1..1
out vec4 fragColor;

uniform dvec2 u_center;       // complex-plane center
uniform double u_scale;       // how many units tall the view is
uniform int u_maxIter;
uniform dvec2 u_resolution;   // screen resolution (width, height)
uniform float u_time;


vec3 hsv2rgb(vec3 c) {
    vec4 K = vec4(1.0, 2.0/3.0, 1.0/3.0, 3.0);
    vec3 p = abs(fract(c.xxx + K.xyz) * 6.0 - K.www);
    return c.z * mix(K.xxx, clamp(p - K.xxx, 0.0, 1.0), c.y);
}

void main() {
    double aspectRatio = u_resolution.x / u_resolution.y;
    dvec2 screenVertex =  dvec2(vPos.x * aspectRatio, vPos.y);

    dvec2 c = u_center + screenVertex * u_scale;

    dvec2 z= dvec2(0.0, 0.0);
    int iter = 0;

    for (int i = 0; i < u_maxIter; i++) {
        // z^2
        double x2 = z.x * z.x;
        double y2 = z.y * z.y;

        // |z| > 2
        if(x2+y2 > 4.0) { // |z|^2 = x^2 + y^2, and 2^2 = 4
            iter = i;
            break;
        }

        // Update z = z^2 + c
        /*
            z = x + iy
            c = a + ib

            z^2 = (x+iy)^2 = x^2 2ixy + (i^2)y^2
            Since i^2 = -1
                    real         imaginary
            z^2 = (x^2 - y^2) + i(2xy)

            Now add c
            z_{n+1} = (x^2 - y^2 + a) + i(2xy + b)
        
        */
        z = dvec2(
            (x2 - y2) + c.x,      // real
            (2.0 * z.x * z.y) + c.y // imaginary
        );

        iter = i + 1;
    }

    if (iter  >= u_maxIter) {
        fragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    float t = float(iter) / float(u_maxIter);
    // Oscillate hue with time
    float hue = 0.95 - 0.95 * t + 0.2 * sin(u_time * 0.5);
    float sat = 0.8;
    float val = 0.6 + 0.4 * t;
    vec3 rgb = hsv2rgb(vec3(hue, sat, val));

    fragColor = vec4(rgb, 1.0);
}