
uniform vec2 u_resolution;
uniform float u_time;

void main() {
    vec2 plasma = (gl_FragColor * 2.0 - u_resolution) / u_resolution.y
    vec2 light, i;
    vec2 waveCoord = plasma * (light += 4.0 - 4.0 * abs(0.7 - dot(plasma, plasma)));
    for(; i.y++ < 8.0; gl_FragColor += (sin(waveCoord.xyyx) + 1.0) * abs(waveCoord.x - waveCoord.y)) {
        waveCoord += cos(waveCoord.yx * i.y + i + u_time) / i.y + 0.7;
    }
    gl_FragColor = tanh(5.0 * exp(light.x - 4.0 - plasma.y * vec4(-1, 1, 2, 0)) / gl_FragColor);
}
