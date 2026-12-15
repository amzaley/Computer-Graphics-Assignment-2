# Ray tracing study guide

Read sections in order. The examples use world-space vectors and linear RGB values unless stated otherwise. The code fragments are shortened expressions from the named functions. Run the tests after building to connect the equations to executable examples.

## 1. Ray tracing fundamentals

Imagine placing a pinhole at the eye and sending one line through each pixel. The first surface on that line determines what the eye sees. A surface can return local lighting or send a new ray toward another surface.

A ray is P(t) = O + tD for t > 0. For O=(0,0,3), D=(0,0,-1), t=2 gives P=(0,0,1). If a sphere is hit at t=2 and a plane at t=4, choose the sphere.

In cpp/geometry.cpp, closestHit narrows the search interval after each hit.

    maxT = t;
    hit.point = ray.at(t);

Keeping one closest hit avoids sorting every intersection. A common mistake is accepting a negative t, which describes a point behind the eye.

**Q** Why trace from the eye? **A** It spends work on visible pixels and avoids sampling the enormous number of light paths that never reach the camera.

## 2. Vector mathematics

Vectors encode directions and displacements. The dot product measures alignment, the cross product constructs a perpendicular direction, and normalization removes length.

a·b = ax bx + ay by + az bz. For a=(3,4,0), |a|=5 and unit(a)=(0.6,0.8,0). Its dot product with (0,1,0) is 0.8. The cross product of (1,0,0) and (0,1,0) is (0,0,1).

cpp/raytracer.hpp defines dot and cross; cpp/geometry.cpp implements unit.

    double len = length(a);
    return a/len;

The actual unit function rejects zero and nonfinite lengths. Normalize directions before using angle formulas. A common error is treating a raw dot product as a cosine.

**Q** What does a negative dot product mean? **A** The vectors form an obtuse angle, so a light can be behind a surface.

## 3. Camera geometry and pixel sampling

The camera supplies an eye and a rectangular screen. Each pixel samples the center of its screen cell. Row zero is the top of the output image.

Let F=unit(forward), R=unit(F×up), U=R×F. The screen point is E+dF+(u-0.5)wR+(0.5-v)hU, where u=(x+0.5)/W and v=(y+0.5)/H. For E=(0,0,3), F=(0,0,-1), up=(0,1,0), d=1, w=h=2, the top-left pixel of a 2×2 image has u=v=0.25 and screen point (-0.5,0.5,2). Normalize screen minus eye for the ray.

cpp/renderer.cpp render caches the basis. cpp/geometry.cpp Camera::ray implements the same geometry for individual rays.

    double u=(x+.5)/width, v=(y+.5)/height;
    Vec3 p=screenCenter+right*((u-.5)*c.width)+up*((.5-v)*c.height);

Fixed mode instead uses the XY screen at z=0 and accepts scenes without up or forward records. Using pixel corners shifts the image and can produce large checker phase errors in grazing views.

**Q** Why use a cross product twice? **A** It creates an orthonormal basis even when the supplied up vector is not perpendicular to forward.

## 4. Sphere intersections

A sphere contains points at distance r from C. Substitute O+tD into |P-C|²=r². With Q=O-C, the quadratic is (D·D)t²+2(Q·D)t+(Q·Q-r²)=0.

The implementation projects first. tc=-(Q·D)/(D·D), Qperp=Q+tcD, and the roots are tc ± sqrt((r²-|Qperp|²)/(D·D)). For O=(0,0,3), D=(0,0,-1), C=(0,0,0), r=1, tc=3 and the roots are 2 and 4. From the center the roots are -1 and 1, so the exit at 1 is accepted.

cpp/geometry.cpp intersect uses the interval bounds to select a root.

    double candidate = centerT-halfChord;
    if (candidate <= minT || candidate >= maxT) candidate = centerT+halfChord;

Projection reduces cancellation for distant small spheres. A common mistake is discarding the entire sphere when the nearer root is negative.

**Q** How is a tangent handled? **A** The radial term is zero and both roots equal tc, provided that t lies in the accepted interval.

## 5. Plane intersections

A plane satisfies n·P+d=0. Substitute P=O+tD and solve t=-(n·O+d)/(n·D). A nearly zero denominator means the ray is parallel.

For n=(0,0,2), d=-4, O=(0,0,5), D=(0,0,-1), t=-((10)-4)/(-2)=3. The point is (0,0,2). Dividing n and d by 2 preserves the same plane.

cpp/scene.cpp readScene normalizes the equation. cpp/geometry.cpp intersect solves it.

    o.centerOrNormal=unit(r.xyz);
    o.radiusOrOffset=r.w/n;

Scaling only the normal moves the plane. A common mistake is dividing by a nearly zero denominator.

**Q** Why reject negative t? **A** The intersection lies behind the ray origin.

## 6. Scene parsing and data structures

The scene reader converts text records into a camera, objects, materials and lights. Records are matched by their order within each kind. For example, the second color belongs to the second object. A directional light has no position record, while a spotlight consumes one.

The ambient record (0.2,0.4,0.6,0.5) becomes RGB (0.1,0.2,0.3). A plane record with normal (0,0,2) and offset -4 becomes normal (0,0,1), offset -2.

cpp/scene.cpp readScene builds vectors and validates record counts. cpp/raytracer.hpp declares Scene, Object, Material and Light.

    s.objects[i].material.color=colors[i].xyz;
    s.objects[i].material.shininess=colors[i].w;

Value-owned vectors and streams manage their lifetimes. The parser checks missing records and invalid vectors. A common mistake is pairing spotlight positions with all lights.

**Q** Why keep geometric and material fields together after parsing? **A** Shading can use the hit object directly without searching the input records again.

## 7. Phong lighting

Ambient approximates light present everywhere. Diffuse depends on the angle between the normal N and direction L toward the light. Specular produces a highlight when the reflected light R aligns with the view V.

C = Ia Kd + sum I [Kd max(N·L,0) + Ks max(R·V,0)^s]. RGB products are componentwise. Here Ks=(0.7,0.7,0.7). For N=L=V=(0,0,1), Kd=(1,0,0), Ia=(0.1,0.1,0.1), I=(0.5,0.5,0.5), s=10, the result is (0.95,0.35,0.35).

cpp/renderer.cpp trace computes the terms.

    double ndotl=std::max(0.0,dot(n,l));
    double spec=rv>0 ? std::pow(rv,mat.shininess) : 0;

The renderer skips lights behind the surface and clamps final channels before conversion to bytes. A common mistake is applying material diffuse color to the white specular term.

**Q** What does shininess change? **A** A larger exponent makes the highlight narrower.

## 8. Checkerboard patterns

Divide plane coordinates into cells and alternate their brightness by parity. Floor is important for negative coordinates. World mode uses x and y as in the assignment example. Planar mode projects onto orthonormal tangent axes to preserve square dimensions on tilted planes.

At scale 0.5, x=-0.1 gives floor(-0.2)=-1 and y=0.1 gives 0. The odd sum yields factor 0.5 in the default diffuse-only mode. The reference option reproduces the sample's special negative-boundary convention and darkens ambient as well.

cpp/renderer.cpp checkerFactor and planarCheckerFactor compute parity.

    double parity=std::fmod(cell(p.x)+cell(p.y),2.0);
    return std::abs(parity)>0.5 ? 0.5 : 1.0;

World projection can stretch on a tilted plane. The default preserves the assignment's coordinate example and diffuse-only wording. A common mistake is integer truncation toward zero.

**Q** Why does Scene 41 look different near the top? **A** Its grazing plane magnifies tiny sample-position shifts. A diagnostic offset fits the reference much better, while the renderer retains pixel centers.

## 9. Directional lights and spotlights

A directional light has parallel rays. A spotlight has a position, a travel direction and a cosine cutoff. L points from the surface toward the source, so the cone test uses -L.

For spotlight travel direction (0,0,-1) and L=(0,0,1), dot(-L,direction)=1. A cutoff of 0.9 accepts it. If L=(1,0,0), the dot is 0 and the light is rejected.

cpp/renderer.cpp lightSample implements the test.

    toward=delta/distance;
    return dot(-toward,light.direction)>=light.cutoff;

The reader normalizes the direction once. A common mistake is comparing the angle in degrees directly with a cosine.

**Q** Does the directional light have a finite distance? **A** No. Its shadow ray extends indefinitely.

## 10. Hard shadows

Before adding a light, send a shadow ray toward it. Any intervening surface blocks that light. A spotlight's ray ends at the source, so objects behind it do not cast a shadow on the hit point.

If the light is 5 units away and a sphere intersects at t=3, it blocks. An intersection at t=7 does not. The code offsets the origin slightly and recomputes the finite distance from that origin.

cpp/renderer.cpp trace uses closestHit with an upper bound.

    double maxT=light.spot ? length(light.position-origin)-epsilon : infinity;

An offset and positive minimum t reduce self-shadowing. Fixed epsilon can be unsuitable for very small or large scenes. A common mistake is excluding the entire hit object, which can hide real occlusion.

**Q** Why are shadows hard? **A** Each light is sampled at one direction or point, with no area-light integration.

## 11. Reflection

A mirror reverses the normal component of the incident direction while keeping its tangent component.

R=D-2(D·N)N. For D=(0.6,0,-0.8) and N=(0,0,1), R=(0.6,0,0.8). Its length remains 1.

cpp/raytracer.hpp reflect gives the formula. cpp/renderer.cpp trace follows the reflected ray.

    Vec3 d=unit(reflect(ray.direction,n));
    return trace(scene,{hit.point+d*(2*epsilon),d},depth+1);

Moving along the outgoing direction preserves the ray line over repeated bounces. A common mistake is reflecting the direction toward the eye instead of the incoming ray.

**Q** Does the mirror use its material color? **A** The assignment's ideal mirror returns the traced color directly.

## 12. Refraction and total internal reflection

Light changes direction when crossing materials with different refractive indices. Snell's law is n1 sin(theta1)=n2 sin(theta2). The normal passed to the formula faces the incoming ray.

With air to glass, eta=1/1.5. At 30 degrees, sin(theta2)=1/3, giving theta2 about 19.47 degrees. For glass to air, eta=1.5. At 50 degrees, 1.5 sin(50°)>1, so transmission is impossible and the ray reflects internally.

cpp/geometry.cpp refract computes k=1-eta²(1-cos²). cpp/renderer.cpp transmitted handles entry, exit and bounded internal reflection. webgl/shaders/raytracer.frag throughGlass uses GLSL refract.

    double k = 1-eta*eta*(1-cosine*cosine);
    if (k < 0) return false;

A ray starting inside a sphere must first use the glass-to-air ratio. A full traversal consumes one optical step. A common mistake is applying the entry ratio at the exit or normalizing the zero vector returned by GLSL on total internal reflection.

**Q** What is the critical angle for glass to air? **A** arcsin(1/1.5), about 41.81 degrees.

## 13. Recursion and termination

A mirror or glass can send a ray into another optical surface. Without a limit, facing mirrors may never terminate.

The CPU starts at depth 0. Five optical transitions can reach an opaque surface at depth 5. A sixth transition returns black. Internal glass reflections have a separate bounded loop.

cpp/renderer.cpp trace implements the depth check.

    if (depth==5) return {};
    return trace(scene,next,depth+1);

The limit bounds work and stack use. A common mistake is counting glass entry and exit as two separate optical steps in this assignment.

**Q** What happens after the limit? **A** An unresolved optical path contributes black.

## 14. CPU and GPU rendering

The CPU loops over pixels and objects. The GPU runs a fragment shader for many pixels in parallel. Both use the same geometry ideas, with different precision and execution constraints.

A 1000×1000 CPU image starts with one million primary rays. With 10 objects, the simple closest-hit loop can test up to ten million objects before secondary and shadow rays. GPU fragments independently perform similar searches.

cpp/renderer.cpp render owns the CPU pixel buffer. webgl/main.js createProgram compiles and links the shaders, then uploads camera and scene uniforms.

    gl.compileShader(shader);
    gl.linkProgram(program);

The CPU uses double precision and the shader uses highp float. A common mistake is expecting identical floating-point edge behavior on both devices.

**Q** Why use a fullscreen quad? **A** It invokes the fragment shader over the drawing buffer, where each fragment generates a camera ray.

## 15. GLSL iterative tracing

GLSL cannot use ordinary recursive shader calls here. The shader keeps a current hit and updates it after each optical transition.

For a mirror followed by glass followed by a diffuse object, iterations 0 and 1 redirect the ray and iteration 2 shades the diffuse hit. The loop also stops on a miss or at the depth limit.

webgl/shaders/raytracer.frag calcColor uses a fixed upper bound.

    for (int depth=0; depth<=MAX_DEPTH; ++depth) {
        if (hit.type==TYPE_DIFFUSE) return shade(hit);

The shader has fixed maximum sphere and light counts. A common mistake is forgetting to update the hit after changing the ray origin and direction.

**Q** Why can the loop return at depth 5? **A** A diffuse hit at that depth is still visible; another optical transition is disallowed.

## 16. FFT, Nyquist, reconstruction and aliasing

An FFT expresses an image as spatial frequencies. A checker repeats across the image and has sharp edges, which require arbitrarily high harmonics in the ideal continuous pattern.

For a two-unit axis with square width 0.5, the fundamental is one cycle per unit or bin 2 over the full axis. At the 5% amplitude threshold, the experiment found bins up to 38. The practical bound is 2×38=76 samples per axis, and the selected power of two is 128. At width 0.25, the corresponding bins are 76 and the selection is 256.

cpp/fft_bonus.cpp Spectrum executes FFTW, main selects the rate, and reconstruct interpolates periodically.

    while (selected<=2*std::max(maxX,maxY) && selected<n) selected*=2;

Sampling below a meaningful frequency folds high frequencies into lower ones. Bilinear reconstruction smooths edges and cannot recover discarded detail. The threshold is a practical criterion, and finite grids or leakage can change measured bins.

**Q** Is 76 a strict lossless sampling rate? **A** No. The ideal checker is not band limited. The program selects 128 for the measured threshold and reports reconstruction error.
