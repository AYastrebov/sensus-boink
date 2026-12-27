/* SPDX-License-Identifier: MIT
 * The shaders of the pair: GLSL ES 1.00, so OpenGL ES 2 is enough.
 * The finishes (satin, soap, metal, stress) are adapted from Booboink's shaders.js and
 * finishes.js (MIT, SlimeCodex; THIRD-PARTY.md), by way of sensus-jelly: without textures, on this mesh.
 * World: the two panels lie on the chest plane y = 0, beside each other, each 0.65 in radius and 1.1 deep; y comes towards the eye.
 */
#define GLSL(...) #__VA_ARGS__ "\n"

/* Face the mannequin. Local y is depth toward us, z points down. */
#define CAMERA GLSL( \
  const highp vec3 EYE = vec3(0.0, 6.0, 0.0); \
  const highp vec3 AHEAD = vec3(0.0, -1.0, 0.0); \
  const highp vec3 UP = vec3(0.0, 0.0, -1.0); )

/* The surface between the two, x at a height: half way between their skins. Neither goes past it, so where they
   meet both are flat, and since each lies on its side of it no depth buffer is needed. */
#define WALL GLSL( \
  uniform highp vec4 u_wall;      /* first and second bending mode, widths; which side: 1 left body, -1 right */ \
  highp float wall(highp float y) { \
    highp float h = clamp(y / 1.1, 0.0, 1.3); \
    return u_wall.x * h * h * (1.5 - 0.5 * h) + u_wall.y * h * h * (3.2 - 4.2 * h) + u_wall.z * min(1.0, h * 2.5); \
  } )

/* ---- a body: springs.h bends it here ---- */
static const char body_vertex[] = CAMERA WALL GLSL(
  attribute highp vec4 a_pos;
  attribute highp vec4 a_normal;
  uniform highp vec4 u_lens;      /* focal length x, y; 1 for satin sheen; x of the foot */
  uniform highp vec4 u_lean;      /* first bending mode x, z; second x, z */
  uniform highp vec4 u_body;      /* stretch, bulge, twist, seconds */
  uniform highp vec4 u_poke;      /* where a finger pressed, and how deep */
  uniform highp vec4 u_push;      /* which way it presses */
  varying highp vec4 v_rest;      /* on the unbent body: what is drawn on it moves with it; and how far the other one is */
  varying highp vec3 v_pos;
  varying highp vec4 v_normal;    /* and how much the skin is stretched here */

  /* Everything is 0 at the foot: the panel stays pinned to the dress form. */
  highp vec3 bend(highp vec3 p) {
    highp float h = p.y / 1.1;
    highp float first = h * h * (1.5 - 0.5 * h);
    highp float second = h * h * (3.2 - 4.2 * h);
    highp float tall = 1.0 + u_body.x;
    highp float wide = 1.0 + (inversesqrt(tall) - 1.0) * min(1.0, h * 2.5) + u_body.y * 4.0 * h * (1.0 - h);
    highp float a = u_body.z * first;
    highp vec3 q = vec3(p.x - a * p.z, p.y * tall, p.z + a * p.x);
    q.xz = q.xz * wide + u_lean.xy * first + u_lean.zw * second;
    q.y -= 0.35 * dot(u_lean.xy, u_lean.xy) * h + 0.30 * dot(u_lean.xy, p.xz) * first;
    highp vec3 d = p - u_poke.xyz;
    q += u_push.xyz * (u_poke.w * exp(-12.0 * dot(d, d)) * min(1.0, h * 4.0));
    q.x += u_lens.w;
    highp float w = wall(q.y);
    highp float room = u_wall.w * (w - q.x);
    q.x = w - u_wall.w * 0.5 * (room + sqrt(room * room + 0.0003));   /* a soft stop, so the edge of the flat is round */
    return q;
  }
  void main() {
    /* The normal comes from two bent neighbours, so it is right for any sum of modes. */
    highp vec3 p = a_pos.xyz * 2.0;
    highp vec3 n = normalize(a_normal.xyz);
    highp vec3 s = normalize(abs(n.y) < 0.9 ? cross(vec3(0.0, 1.0, 0.0), n) : cross(vec3(1.0, 0.0, 0.0), n));
    highp vec3 t = cross(n, s);
    highp vec3 q = bend(p);
    highp vec3 bent = cross(bend(p + s * 0.02) - q, bend(p + t * 0.02) - q);
    highp float area = max(length(bent), 0.000001);
    v_normal = vec4(bent / area, area / 0.0004 - 1.0);
    v_rest = vec4(p, u_wall.w * (wall(q.y) - q.x));
    v_pos = q;
    highp vec3 e = q - EYE;
    gl_Position = vec4(e.x * u_lens.x, dot(e, UP) * u_lens.y, 0.0, dot(e, AHEAD));
  }
);

static const char ground_vertex[] = GLSL(
  attribute highp vec4 a_pos;
  varying highp vec2 v_screen;
  void main() { v_screen = a_pos.xy; gl_Position = vec4(a_pos.xy, 0.0, 1.0); }
);

/* ---- fragment shaders. Colours are display values, not linear ones. ----
   "#define LOOK n" goes before this text: 0 satin, 1 soap bubble, 2 liquid metal, 3 stress map. */
#define FRAGMENT_HEAD \
  "#ifdef GL_OES_standard_derivatives\n" \
  "#extension GL_OES_standard_derivatives : enable\n" \
  "#endif\n" \
  "#ifdef GL_FRAGMENT_PRECISION_HIGH\n" \
  "precision highp float;\n" \
  "#else\n" \
  "precision mediump float;\n" \
  "#endif\n" \
  "#ifdef GL_OES_standard_derivatives\n" \
  "#define WIDTH(x, other) max(fwidth(x), 0.00001)\n" \
  "#else\n" \
  "#define WIDTH(x, other) (other)\n" \
  "#endif\n" \
  /* less than one step of 8 bits, against bands in the dark */ \
  "float grain() { return (fract(52.9829 * fract(dot(gl_FragCoord.xy, vec2(0.06711, 0.00584)))) - 0.5) / 255.0; }\n"

/* Fixed dress form behind the two moving panels. Coordinates on the chest plane. */
#define DRESS GLSL( \
  vec3 studio(vec3 c, float y) { \
    vec3 wall = mix(vec3(0.19,0.10,0.16),vec3(0.37,0.22,0.27),smoothstep(-1.2,1.2,y)); \
    return mix(c,wall,smoothstep(0.84,1.50,abs(y))); \
  } \
  vec3 dress(vec2 p, vec4 lean) { \
    float x = abs(p.x), y = p.y; \
    float side = 1.18 + 0.20*smoothstep(-1.26,0.15,y) - 0.085*exp(-9.0*(y-0.75)*(y-0.75)); \
    float edge = side-x; \
    float light = 0.93-0.05*p.x-0.11*x*x; \
    float hollow = exp(-20.0*x*x-3.0*(y-0.07)*(y-0.07)); \
    vec3 skin = vec3(0.99,0.67,0.51)*(light-0.46*hollow); \
    skin += vec3(0.30,0.27,0.22)*exp(-14.0*abs(edge))*smoothstep(-0.8,1.1,p.x); \
    vec2 shift = p.x < 0.0 ? lean.xy : lean.zw; \
    vec2 under = vec2(x-0.73-0.34*sign(p.x)*shift.x,y+0.36+0.36*shift.y); \
    skin *= 0.42+0.58*smoothstep(0.14,0.58,dot(under,under)); \
    float strap = abs(x-0.90+0.29*(y-0.49)); \
    float cord = min(max(strap,y < 0.49 ? 1.0 : 0.0),max(abs(y+0.60),x-0.50)); \
    skin = mix(skin,vec3(0.59,0.03,0.10),1.0-smoothstep(0.013,0.023,cord)); \
    vec3 bg = vec3(0.31,0.18,0.23)+vec3(0.19,0.11,0.09)*max(0.0,1.0-0.3*dot(p,p)); \
    return mix(bg,skin,smoothstep(-0.01,0.01,edge)); \
  } \
) \

static const char ground_fragment[] = FRAGMENT_HEAD DRESS GLSL(
  uniform highp vec4 u_lens;
  uniform highp vec4 u_lean;
  varying highp vec2 v_screen;
  void main() {
    vec2 p = v_screen * 6.0 / u_lens.xy;
    gl_FragColor = vec4(studio(dress(p,u_lean),p.y)+grain(),1.0);
  }
);

static const char body_fragment[] = FRAGMENT_HEAD CAMERA DRESS GLSL(
  uniform highp vec4 u_lens;
  uniform highp vec4 u_lean;
  uniform highp vec4 u_body;
  uniform highp vec4 u_push;      /* w: 0 the left one's flavour, 1 the right one's */
  varying highp vec4 v_rest;
  varying highp vec3 v_pos;
  varying highp vec4 v_normal;

  /* From here on x is right, y up and z towards the camera. */
  vec3 seen(vec3 d) { return vec3(d.x, dot(d, UP), -dot(d, AHEAD)); }

  float card(vec2 at, vec2 low, vec2 high, float soft) {
    vec2 s = smoothstep(low - soft, low + soft, at) * (1.0 - smoothstep(high - soft, high + soft, at));
    return s.x * s.y;
  }
  /* A photographer's studio: a pale sweep, a dark horizon, softboxes. */
  float room(vec3 r, float soft) {
    float sweep = mix(0.07, 0.42, smoothstep(0.02, 0.30 + soft, r.y));
    sweep = mix(sweep, 0.88, smoothstep(0.50, 0.93, r.y));
    sweep = mix(sweep, 0.72, smoothstep(-0.28, -0.85, r.y));
    vec2 at = vec2(atan(r.x, r.z), r.y);
    sweep = mix(sweep, 0.06, card(at, vec2(0.18, -0.08), vec2(1.00, 0.68), soft));
    sweep = mix(sweep, 1.0, card(at, vec2(-1.30, 0.26), vec2(-0.52, 0.82), soft));
    sweep = mix(sweep, 0.95, card(at, vec2(-0.30, 0.74), vec2(0.85, 0.92), soft));
    sweep = mix(sweep, 1.0, card(at, vec2(1.22, -0.18), vec2(1.52, 0.76), soft));
    return mix(sweep, 0.95, card(at, vec2(-2.04, -0.20), vec2(-1.85, 0.80), soft));
  }
  float glint(vec3 r, vec3 axis, float focus) { return pow(max(0.0, dot(r, normalize(axis))), focus); }
)
GLSL(
  /* Interpolate signed offsets before taking abs: blending two finished
     outlines can erase the cloth between the moving panel and fixed strap. */
  float hemAt(vec2 plane) {
    float side = 2.0*u_push.w-1.0;
    float z = v_rest.z;
    float t = smoothstep(-0.25,0.49,plane.y);
    float offset = mix(side*v_rest.x-0.09+0.065*z,
                       side*plane.x-0.90+0.29*max(plane.y-0.49,0.0),t);
    float width = mix(0.58*(z+0.44)+0.035,0.018+0.62*(0.50-plane.y),t);
    return max(0.018,width)-abs(offset);
  }
)
  "#if LOOK == 0\n"
GLSL(
  vec3 finish(vec3 n, vec3 v, vec3 r, float face, vec3 wn, vec3 wv) {
    float key = dot(n,normalize(vec3(-0.82,0.74,0.63)));
    float rim = max(0.0,dot(n,normalize(vec3(1.0,0.45,-0.22))));
    float shade = smoothstep(-0.74,0.78,key);
    vec3 skin = mix(vec3(0.45,0.19,0.13),vec3(0.96,0.65,0.49),shade);
    skin += vec3(0.48,0.41,0.35)*rim*rim;
    float x = v_rest.x * (2.0*u_push.w-1.0);
    float z = v_rest.z;
    float hem = hemAt(vec2(v_pos.x,-v_pos.z)*(6.0/(6.0-v_pos.y)));
    float fold = sin(43.0*x+7.0*z)*smoothstep(0.41,0.83,z);
    vec3 cloth = mix(vec3(0.23,0.008,0.05),vec3(0.77,0.065,0.14),shade);
    cloth *= 1.0+0.24*fold-0.28*exp(-95.0*abs(hem-0.034));
    if (u_lens.z > 0.5) {
      float sheen = max(0.0,dot(n,normalize(vec3(-0.46,0.42,0.8))));
      cloth += vec3(0.13,0.066,0.063)*pow(sheen,10.0)+vec3(0.28,0.048,0.058)*rim;
      skin += vec3(0.14,0.12,0.10)*pow(sheen,16.0);
    }
    return mix(skin,cloth,smoothstep(-0.007,0.007,hem));
  }
)
  "#elif LOOK == 1\n"
GLSL(
  vec3 finish(vec3 n, vec3 v, vec3 r, float face, vec3 wn, vec3 wv) {
    float time = u_body.w * 0.34;
    vec2 eddy = (v_rest.xy + vec2(0.34, -0.24) * v_rest.z) * 5.0;
    eddy += 1.27 * sin(eddy.yx * 0.77 + time + sin(eddy * 0.55 - time));
    eddy += 0.84 * sin(eddy.yx * 1.63 + cos(eddy.xy + time));
    /* the film drains: thick at the foot, thin on top */
    float film = 720.0 - 330.0 * v_rest.y + 34.0 * sin(eddy.x * 0.9) + 16.0 * sin(eddy.y * 1.7);
    float way = 2.0 * film * sqrt(1.33 * 1.33 - 1.0 + face * face);
    vec3 colour = 0.5 - 0.5 * cos(6.2831853 * way / vec3(650.0, 530.0, 445.0));
    colour.b += 0.35 * colour.g;
    float light = room(r, 0.10);
    float fresnel = pow(1.0 - face, 2.2);
    vec3 c = vec3(0.018, 0.025, 0.06) + colour * (0.15 + light * 0.41 + fresnel * 1.3);
    c += vec3(0.01, 0.035, 0.1) * (1.0 - face * 0.6);
    float white = glint(r, vec3(-0.72, 0.79, 0.21), 137.0) + 0.72 * glint(r, vec3(0.8, 0.3, -0.42), 122.0);
    return c + white + 0.45 * fresnel + 0.15 * light * light * light * light;
  }
)
  "#elif LOOK == 2\n"
GLSL(
  vec3 finish(vec3 n, vec3 v, vec3 r, float face, vec3 wn, vec3 wv) {
    float time = u_body.w;
    vec2 p = v_rest.xy + v_rest.z * vec2(0.17, -0.24);
    vec2 flow = sin(p.yx * 9.0 + 2.1 * sin(p * 4.5 + time) - 2.0 * time);
    r = reflect(-v, normalize(n + vec3(flow * 0.022, 0.0)));
    float a = 0.30 + 0.12 * sin(time * 0.58);
    r.xy = mat2(cos(a), sin(a), -sin(a), cos(a)) * r.xy;
    vec3 silver = room(r, 0.05) * mix(vec3(0.96, 0.98, 1.02), vec3(1.06, 0.80, 0.42), u_push.w);
    float strip = r.x - 0.44 * r.z + 0.24 * r.y;
    float gleam = exp(-170.0 * strip * strip) * smoothstep(-0.42, 0.46, r.z);
    silver += (mix(vec3(1.0), vec3(1.0, 0.92, 0.70), u_push.w) - silver) * gleam * 0.80;
    return silver * 1.02 + mix(vec3(0.73, 0.84, 1.0), vec3(1.0, 0.80, 0.45), u_push.w) * pow(1.0 - face, 5.0);
  }
)
  "#else\n"
GLSL(
  vec3 finish(vec3 n, vec3 v, vec3 r, float face, vec3 wn, vec3 wv) {
    float light = 0.5 + 0.5 * dot(n, normalize(vec3(-0.65, 0.82, 0.68)));
    float strain = abs(v_normal.w);
    vec3 hot = mix(vec3(1.0, 0.77, 0.155), vec3(0.98, 0.075, 0.035), smoothstep(0.08, 0.40, strain));
    vec3 cold = mix(vec3(0.1, 0.8, 1.0), vec3(0.08, 0.19, 0.96), smoothstep(0.08, 0.40, strain));
    vec3 map = mix(vec3(0.85, 0.9, 0.95), v_normal.w < 0.0 ? cold : hot, smoothstep(0.01, 0.14, strain));
    float bands = strain * 12.0;
    float aa = max(0.008, WIDTH(bands, 0.05));
    float contour = (1.0 - smoothstep(0.0, aa, abs(fract(bands + 0.5) - 0.5))) * smoothstep(0.5, 0.95, bands) * (1.0 - smoothstep(0.24, 0.68, aa));
    return map * (0.39 + 0.63 * light - 0.15 * contour) + 0.14 * pow(1.0 - face, 3.0);
  }
)
  "#endif\n"
GLSL(
  void main() {
    vec3 wn = normalize(v_normal.xyz);
    vec3 wv = normalize(EYE - v_pos);
    vec3 n = seen(wn);
    vec3 v = seen(wv);
    float face = clamp(dot(n, v), 0.0, 1.0);
    vec3 c = finish(n, v, reflect(-v, n), face, wn, wv);
    c *= mix(0.42, 1.0, smoothstep(0.0, 0.38, v_rest.y));   /* less light reaches the foot */
    c *= mix(0.50, 1.0, smoothstep(0.0, 0.30, v_rest.w));   /* nor the side where the other one stands */
    vec2 plane = vec2(v_pos.x,-v_pos.z) * (6.0 / (6.0 - v_pos.y));
    if (LOOK == 0 && plane.y > 0.14) {
      float join = max(1.0-smoothstep(0.14,0.59,plane.y),smoothstep(-0.012,0.0,hemAt(plane))*(1.0-smoothstep(0.49,0.58,plane.y)));
      c = mix(dress(plane,u_lean.xyxy),c,join);
    }
    c = studio(c,plane.y);
    gl_FragColor = vec4(clamp(c + grain(), 0.0, 1.0), 1.0);
  }
);
