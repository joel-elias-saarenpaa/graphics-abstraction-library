@vs
void main() {
  vec2 uv = vec2( ( gl_VertexIndex << 1 ) & 2, gl_VertexIndex & 2 );
  gl_Position = vec4( uv * 2.0 - 1.0, 0.0, 1.0 );
}
@end

@fs

#extension GL_EXT_buffer_reference2   : require
#extension GL_EXT_scalar_block_layout : require
#extension GL_ARB_gpu_shader_int64    : require

layout( buffer_reference, scalar, buffer_reference_align = 4 )
readonly buffer RaymarchRoot {
  float screen_w;
  float screen_h;
  float time;
  float fall_speed;
  float lens_strength;
  float hue_offset;
  float spaghetti;
  float chaos;
  float mouse_x;
  float mouse_y;
};

layout( push_constant ) uniform PC {
  uint64_t root;
} pc;

layout( location = 0 ) out vec4 frag_color;

#define MAX_STEPS 120
#define MAX_DIST  80.0
#define TAU       6.2831853
#define HORIZON   0.55

float loopPhase( float time, float fallSpeed ) {
  return fract( time * max( fallSpeed, 0.35 ) * 0.09 );
}

float easeLoop( float phase ) {
  float j = 1.0 - abs( phase * 2.0 - 1.0 );
  return j * j * ( 3.0 - 2.0 * j );
}

float loopSin( float phase, float cycles, float off ) {
  return sin( TAU * ( phase * cycles + off ) );
}

vec3 loopOffset( float phase, float amp, float off ) {
  float a = TAU * ( phase + off );
  float b = TAU * ( phase * 2.0 + off * 1.37 );
  return vec3( cos( a ), sin( a ), cos( b ) ) * amp;
}

mat2 rot( float a ) {
  float c = cos( a );
  float s = sin( a );
  return mat2( c, s, -s, c );
}

float hash11( float p ) {
  p = fract( p * 0.1031 );
  p *= p + 33.33;
  p *= p + p;
  return fract( p );
}

vec3 hash33( vec3 p ) {
  p = vec3(
    dot( p, vec3( 127.1, 311.7,  74.7 ) ),
    dot( p, vec3( 269.5, 183.3, 246.1 ) ),
    dot( p, vec3( 113.5, 271.9, 124.6 ) )
  );
  return fract( sin( p ) * 43758.5453 );
}

float hash13( vec3 p ) {
  p  = fract( p * vec3( 0.1031, 0.1030, 0.0973 ) );
  p += dot( p, p.yzx + 33.33 );
  return fract( ( p.x + p.y ) * p.z );
}

float vnoise( vec3 p ) {
  vec3 i = floor( p );
  vec3 f = fract( p );
  f = f * f * ( 3.0 - 2.0 * f );

  float n000 = hash13( i + vec3( 0, 0, 0 ) );
  float n100 = hash13( i + vec3( 1, 0, 0 ) );
  float n010 = hash13( i + vec3( 0, 1, 0 ) );
  float n110 = hash13( i + vec3( 1, 1, 0 ) );
  float n001 = hash13( i + vec3( 0, 0, 1 ) );
  float n101 = hash13( i + vec3( 1, 0, 1 ) );
  float n011 = hash13( i + vec3( 0, 1, 1 ) );
  float n111 = hash13( i + vec3( 1, 1, 1 ) );

  float nx00 = mix( n000, n100, f.x );
  float nx10 = mix( n010, n110, f.x );
  float nx01 = mix( n001, n101, f.x );
  float nx11 = mix( n011, n111, f.x );

  float nxy0 = mix( nx00, nx10, f.y );
  float nxy1 = mix( nx01, nx11, f.y );

  return mix( nxy0, nxy1, f.z );
}

float fbm( vec3 p ) {
  float s = 0.0;
  float a = 0.5;

  for ( int i = 0; i < 4; ++i ) {
    s += a * vnoise( p );
    p = p * 2.07 + vec3( 1.7, 9.2, 4.3 );
    a *= 0.5;
  }

  return s;
}

float dragAngle( vec3 p, float phase ) {
  float r = length( p );

  return (
    loopSin( phase, 1.0, 0.00 ) * 0.75 +
    loopSin( phase, 2.0, 0.17 ) * 0.25
  ) * ( 0.35 + 1.25 / ( r + 0.45 ) );
}

vec3 tidal( vec3 p, float k ) {
  float r = length( p ) + 1e-3;
  vec3 dir = p / r;

  float radial  = dot( p, dir );
  vec3 tangent  = p - dir * radial;
  float pull    = 1.0 / ( r * 0.6 + 0.2 );

  radial  *= 1.0 + k * pull;
  tangent *= 1.0 / ( 1.0 + k * pull * 0.7 );

  return dir * radial + tangent;
}

vec3 sampleStarCell( vec3 p, float chaos, float outboundBlend ) {
  vec3 cell = floor( p );
  vec3 f    = fract( p ) - 0.5;

  vec3 h = hash33( cell );

  float spawn   = hash11( dot( cell, vec3( 17.1, 43.7, 91.3 ) ) );
  float density = mix( 0.015, 0.035, chaos );

  if ( spawn > density ) {
    return vec3( 0.0 );
  }

  vec3 off = ( h - 0.5 ) * 0.65;
  vec3 d   = f - off;

  float r2   = dot( d, d );
  float core = exp( -r2 * 1000.0 );
  float halo = exp( -r2 * 85.0 ) * 0.07;

  float mag = pow(
    hash11( cell.x * 13.7 + cell.y * 41.3 + cell.z * 91.1 ),
    4.8
  );

  float temp = hash11( dot( cell, vec3( 5.7, 19.1, 37.9 ) ) );

  vec3 warm  = vec3( 1.0, 0.72, 0.42 );
  vec3 white = vec3( 1.0, 0.97, 0.91 );
  vec3 blue  = vec3( 0.70, 0.82, 1.0 );

  vec3 starCol = mix( warm, white, smoothstep( 0.15, 0.55, temp ) );
  starCol      = mix( starCol, blue, smoothstep( 0.72, 1.0, temp ) );

  vec3 exitTint = vec3( 0.72, 0.86, 1.18 );
  starCol = mix( starCol, starCol * exitTint, outboundBlend * 0.60 );

  return starCol * ( core + halo ) * mag * 2.0;
}

vec3 starfield( vec3 p, float phase, float chaos, float outboundBlend ) {
  float scale = 0.52;
  vec3 q = p * scale;

  q.xz *= rot( -dragAngle( p, phase ) * 0.06 );

  return sampleStarCell( q, chaos, outboundBlend ) * 0.48;
}

vec3 sampleShardCell( vec3 p, float phase, float spag, float chaos ) {
  vec3 cell = floor( p );
  vec3 f    = fract( p ) - 0.5;

  vec3 h     = hash33( cell );
  float life = hash11( dot( cell, vec3( 7.0, 13.0, 23.0 ) ) );

  vec3 off = ( h - 0.5 ) * 0.7;
  vec3 d   = f - off;

  float cycles = 1.0 + floor( life * 3.0 );

  float spin =
      TAU * ( phase * cycles + h.x )
    + loopSin( phase, 2.0, h.y ) * 0.65;

  d.xy *= rot( spin );
  d.yz *= rot( spin * 0.7 + h.y * TAU );

  vec3 axis = vec3(
    1.0 + h.x * 1.2,
    0.4 + h.y * 0.6,
    1.0 + h.z * 1.2
  );

  vec3 dd = d * axis * 20.0;
  float r2 = dot( dd, dd );

  float exist = 0.5 + 0.5 * loopSin( phase, cycles, life );
  exist = pow( exist, mix( 1.5, 4.0, chaos ) );

  float shape = exp( -r2 * 12.0 ) * exist;

  return vec3( 1.0 ) * shape;
}

vec3 shardField( vec3 p, float phase, float spag, float chaos ) {
  vec3 q = tidal( p, spag ) * 0.7;
  q.xz *= rot( dragAngle( p, phase ) );
  return sampleShardCell( q, phase, spag, chaos );
}

vec3 accretion( vec3 p, float phase, float chaos, float outboundBlend ) {
  float r   = length( p.xz );
  float ang = atan( p.z, p.x );

  ang += TAU * phase;
  ang += loopSin( phase, 1.0, 0.11 ) * ( 0.55 + 1.15 / ( r + 0.28 ) );

  float innerCut = smoothstep( HORIZON * 1.06, HORIZON * 1.30, r );
  float outerCut = 1.0 - smoothstep( 3.4, 6.0, r );
  float radial   = innerCut * outerCut;

  float thickness = exp( -p.y * p.y * 110.0 );
  float disk      = radial * thickness;

  vec3 q = vec3(
    cos( ang ) * r,
    p.y * 2.2,
    sin( ang ) * r
  );

  vec3 o1 = loopOffset( phase, 0.75, 0.00 );
  vec3 o2 = loopOffset( phase, 1.15, 0.31 );
  vec3 o3 = loopOffset( phase, 1.70, 0.67 );

  float n1 = fbm( q * 1.8  + o1 );
  float n2 = fbm( q * 4.8  + vec3( 4.0, 0.0, 1.0 ) + o2 );
  float n3 = fbm( q * 10.5 + vec3( 2.0, 0.0, 0.0 ) + o3 );

  float streaks  = 0.18 + pow( n1, 2.4 ) * 0.95 + pow( n2, 5.0 ) * 0.55;
  float hotspots = pow( max( n3 - 0.58, 0.0 ) / 0.42, 5.5 ) * 2.4;

  float beaming = 0.38 + 1.55 * pow( max( 0.0, cos( ang - 0.45 ) ), 3.5 );
  float dens = disk * ( streaks + hotspots * 0.9 );

  vec3 outerWarm = vec3( 0.20, 0.035, 0.010 );
  vec3 midWarm   = vec3( 1.00, 0.50, 0.10 );
  vec3 innerWarm = vec3( 1.18, 1.05, 0.92 );

  vec3 outerCool = vec3( 0.035, 0.060, 0.120 );
  vec3 midCool   = vec3( 0.35, 0.72, 1.10 );
  vec3 innerCool = vec3( 1.05, 1.15, 1.35 );

  vec3 outer = mix( outerWarm, outerCool, outboundBlend );
  vec3 mid   = mix( midWarm,   midCool,   outboundBlend );
  vec3 inner = mix( innerWarm, innerCool, outboundBlend );

  float innerHeat = 1.0 - smoothstep( HORIZON * 1.10, 2.3, r );
  float midHeat   = 1.0 - smoothstep( HORIZON * 1.28, 4.0, r );

  vec3 baseCol = mix( outer, mid, midHeat );
  baseCol      = mix( baseCol, inner, innerHeat * innerHeat );

  vec3 diskCol = baseCol * dens * beaming * 4.15;

  vec3 flareWarm = vec3( 1.7, 1.45, 1.25 );
  vec3 flareCool = vec3( 1.20, 1.35, 1.65 );
  vec3 flareTint = mix( flareWarm, flareCool, outboundBlend );

  vec3 flare = flareTint * hotspots * disk * beaming * 2.35;

  return diskCol + flare;
}

vec3 photonHalo( float minR, float throatPulse, float outboundBlend ) {
  float ringCore = exp( -pow( ( minR - HORIZON * 1.055 ) / ( HORIZON * 0.030 ), 2.0 ) );
  float ringGlow = exp( -pow( ( minR - HORIZON * 1.17  ) / ( HORIZON * 0.10  ), 2.0 ) );
  float outer    = exp( -pow( ( minR - HORIZON * 1.38  ) / ( HORIZON * 0.22  ), 2.0 ) );
  float bloom    = exp( -pow( ( minR - HORIZON * 1.70  ) / ( HORIZON * 0.42  ), 2.0 ) );

  vec3 coreWarm = vec3( 1.35, 1.10, 0.82 );
  vec3 glowWarm = vec3( 1.00, 0.58, 0.18 );
  vec3 haloWarm = vec3( 0.90, 0.30, 0.08 );

  vec3 coreCool = vec3( 1.00, 1.10, 1.35 );
  vec3 glowCool = vec3( 0.40, 0.72, 1.20 );
  vec3 haloCool = vec3( 0.18, 0.35, 0.90 );

  vec3 coreCol  = mix( coreWarm, coreCool, outboundBlend ) * ringCore * ( 3.2 + throatPulse * 0.9 );
  vec3 glowCol  = mix( glowWarm, glowCool, outboundBlend ) * ringGlow * ( 1.40 + throatPulse * 0.55 );
  vec3 haloCol  = mix( haloWarm, haloCool, outboundBlend ) * outer * 0.42;
  vec3 bloomCol = mix( glowWarm, glowCool, outboundBlend ) * bloom * ( 0.32 + throatPulse * 0.12 );

  return coreCol + glowCol + haloCol + bloomCol;
}

void main() {
  RaymarchRoot d = RaymarchRoot( pc.root );

  vec2 res = vec2( d.screen_w, d.screen_h );
  vec2 p =
    ( vec2( gl_FragCoord.x, res.y - gl_FragCoord.y ) * 2.0 - res ) /
    min( res.x, res.y );

  float time      = d.time;
  float fallSpeed = d.fall_speed;
  float lensStr   = d.lens_strength;
  float spag      = d.spaghetti;
  float chaos     = d.chaos;

  float phase = loopPhase( time, fallSpeed );

  // Two-mouth wormhole loop:
  // 0.00 = far from orange hole
  // 0.25 = enter orange throat
  // 0.50 = far from blue hole after exiting opposite side
  // 0.75 = enter blue throat
  // 1.00 = far from orange hole again
  float mouthWave = cos( TAU * phase );
  float worm      = abs( mouthWave );

  float journey = 1.0 - worm;
  float ease    = journey * journey * ( 3.0 - 2.0 * journey );

  // +1 = orange side, -1 = blue side.
  float sideSign = mouthWave >= 0.0 ? 1.0 : -1.0;

  // Orange while on the orange side, blue while on the blue side.
  // The fades happen near the throat moments so the loop remains seamless.
  float outboundBlend =
    smoothstep( 0.26, 0.36, phase ) *
    ( 1.0 - smoothstep( 0.76, 0.86, phase ) );

  float FAR_CAM  = 22.0;
  float THROAT_R = HORIZON + 0.34;
  float camR     = mix( FAR_CAM, THROAT_R, ease );

  float throatPulse = exp( -pow( ( journey - 1.0 ) / 0.09, 2.0 ) );

  float spiralPull = ease * ease;

  float yaw =
      phase * TAU * 0.75
    + spiralPull * 2.6
    + throatPulse * 1.1
    + loopSin( phase, 1.0, 0.23 ) * 0.08;

  float pitch =
      0.055
    + 0.015 * loopSin( phase, 1.0, 0.41 )
    + throatPulse * 0.020;

  vec3 orbitDir = normalize( vec3(
    cos( yaw ) * cos( pitch ),
    sin( pitch ),
    sin( yaw ) * cos( pitch )
  ) );

  // Flip to the opposite side after each throat pass.
  // This makes the camera exit from the other side with carried momentum.
  vec3 ro = orbitDir * camR * sideSign;

  vec3 fwd   = normalize( -ro );
  vec3 up0   = vec3( 0.0, 1.0, 0.0 );
  vec3 right = normalize( cross( fwd, up0 ) );
  vec3 up    = cross( right, fwd );

  float roll =
      loopSin( phase, 1.0, 0.62 ) * 0.03
    + spiralPull * 0.22
    + throatPulse * 0.18;

  float cr = cos( roll );
  float sr = sin( roll );

  vec3 r2 =  right * cr + up * sr;
  vec3 u2 = -right * sr + up * cr;

  vec2 pp = p * ( 1.0 + throatPulse * 0.10 );

  vec3 rd = normalize(
    fwd * ( 1.08 - throatPulse * 0.05 ) +
    r2 * pp.x +
    u2 * pp.y * ( 1.0 + throatPulse * 0.05 )
  );

  rd.xz *= rot( spiralPull * 0.18 + throatPulse * 0.10 );

  float t     = 0.05;
  vec3  col   = vec3( 0.0 );
  float trans = 1.0;
  float minR  = 1e9;

  for ( int i = 0; i < MAX_STEPS; ++i ) {
    vec3 pos = ro + rd * t;

    float r = length( pos );
    minR = min( minR, r );

    vec3 g = -pos / ( r * r * r + 0.04 );

    vec3 tangent = normalize( vec3( -pos.z, 0.0, pos.x ) + vec3( 1e-5 ) );

    // Reverse the swirl on the blue side so it feels like the second hole
    // has opposite handedness / repulsion.
    float swirl = sideSign * ( 0.010 + throatPulse * 0.010 ) / ( r + 0.45 );

    rd = normalize(
      rd
      + g * lensStr * ( 0.024 + throatPulse * 0.012 )
      + tangent * swirl
    );

    if ( r < HORIZON ) {
      trans = 0.0;
      break;
    }

    float stepLen = mix( 0.04, 0.52, smoothstep( HORIZON, 8.0, r ) );

    vec3 emit = vec3( 0.0 );

    emit += starfield( pos, phase, chaos, outboundBlend );
    emit += shardField( pos, phase, spag, chaos ) * 0.008;
    emit += accretion( pos, phase, chaos, outboundBlend );

    float lum   = dot( emit, vec3( 0.299, 0.587, 0.114 ) );
    float sigma = lum * 0.54;
    float aT    = exp( -sigma * stepLen );

    col   += emit * trans * stepLen;
    trans *= aT;

    t += stepLen;
    if ( trans < 0.005 || t > MAX_DIST ) break;
  }

  col += photonHalo( minR, throatPulse, outboundBlend );

  float vig = 1.0 - dot( p, p ) * 0.18;
  col *= clamp( vig, 0.0, 1.0 );

  vec3 warmGrade = vec3( 1.02, 0.98, 0.95 );
  vec3 coolGrade = vec3( 0.94, 1.00, 1.10 );
  col *= mix( warmGrade, coolGrade, outboundBlend );

  col = col / ( 1.0 + col * 0.34 );
  col = pow( col, vec3( 0.84 ) );

  float alpha = 1.0 - t * ( 0.010 + 0.006 * loopSin( phase, 1.0, 0.0 ) );
  alpha = clamp( alpha, 0.0, 1.0 );

  frag_color = vec4( col, alpha );
}
@end
