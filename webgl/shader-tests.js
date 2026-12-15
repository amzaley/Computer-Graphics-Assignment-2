// Run with /?test=1 to exercise the real linked shader on a WebGL2 framebuffer.
function runShaderTests(gl, program, canvas) {
    canvas.width=65;
    canvas.height=65;
    gl.viewport(0,0,65,65);
    const quad=createFullscreenQuad(gl);
    const loc=name=>gl.getUniformLocation(program,name);
    const vec=(name,value)=>gl.uniform3fv(loc(name),value);
    const num=(name,value)=>gl.uniform1f(loc(name),value);
    const integer=(name,value)=>gl.uniform1i(loc(name),value);
    gl.uniform2iv(loc("uResolution"),[65,65]);
    vec("cam.pos",[0,0,0]);
    vec("cam.forward",[0,0,-1]);
    vec("cam.right",[1,0,0]);
    vec("cam.up",[0,1,0]);
    vec("uPlane.point",[0,-100,0]);
    vec("uPlane.normal",[0,1,0]);
    vec("uPlane.color",[.6,.6,.6]);
    num("uPlane.shininess",20);
    integer("uNumLights",1);
    vec("uLights[0].direction",[0,0,-1]);
    vec("uLights[0].color",[.3,.3,.3]);
    num("uLights[0].shininess",20);
    num("uLights[0].cutoff",-1);
    function sphere(i,center,radius,color,type) {
        const prefix="uSpheres["+i+"].";
        vec(prefix+"center",center);
        num(prefix+"radius",radius);
        vec(prefix+"color",color);
        integer(prefix+"type",type);
        num(prefix+"shininess",20);
    }
    function pixel() {
        gl.bindVertexArray(quad.vao);
        gl.drawArrays(gl.TRIANGLE_STRIP,0,4);
        const result=new Uint8Array(4);
        gl.readPixels(32,32,1,1,gl.RGBA,gl.UNSIGNED_BYTE,result);
        return Array.from(result);
    }
    const results=[];
    function check(name,condition,values) {
        results.push({name,passed:!!condition,values});
    }
    integer("uNumSpheres",0);
    let p=pixel();
    check("black background",p[0]===0 && p[1]===0 && p[2]===0,p);
    integer("uNumSpheres",1);
    sphere(0,[0,0,-3],1,[1,0,0],0);
    p=pixel();
    check("opaque sphere and directional lighting",p[0]>p[1] && p[0]>20,p);
    integer("uNumSpheres",2);
    sphere(0,[0,0,-3],1,[1,0,0],1);
    sphere(1,[0,0,2],.5,[0,1,0],0);
    vec("uLights[0].direction",[0,0,1]);
    p=pixel();
    check("mirror reflection",p[1]>p[0] && p[1]>20,p);
    sphere(0,[0,0,-3],1,[1,0,0],2);
    sphere(1,[0,0,-6],1,[0,1,0],0);
    vec("uLights[0].direction",[0,0,-1]);
    p=pixel();
    check("glass transmission",p[1]>p[0] && p[1]>20,p);
    // Oblique entry and exit, with the target placed on the Snell ray.
    const alpha=Math.asin(.5), beta=Math.asin(.5/1.5), theta=alpha-beta;
    const entry=[0,0,Math.sqrt(.75)];
    const exit=[Math.sin(theta)*2*Math.cos(beta),0,
                entry[2]-Math.cos(theta)*2*Math.cos(beta)];
    const outgoing=[Math.sin(2*theta),0,-Math.cos(2*theta)];
    vec("cam.pos",[0,0,3]);
    sphere(0,[.5,0,0],1,[1,0,0],2);
    sphere(1,exit.map((v,i)=>v+3*outgoing[i]),.08,[0,1,0],0);
    p=pixel();
    check("oblique glass entry and exit",p[1]>p[0] && p[1]>20,p);
    const insideExit=[.5,0,-Math.sqrt(.75)];
    const bend=1.5*Math.sqrt(.75)-Math.sqrt(1-2.25*.25);
    const insideDir=[-insideExit[0]*bend,0,-1.5-insideExit[2]*bend];
    vec("cam.pos",[.5,0,0]);
    sphere(0,[0,0,0],1,[1,0,0],2);
    sphere(1,insideExit.map((v,i)=>v+3*insideDir[i]),.08,[0,1,0],0);
    p=pixel();
    check("oblique exit from inside glass",p[1]>p[0] && p[1]>20,p);
    // Starting inside at impact parameter 0.9 causes total internal reflection.
    vec("cam.pos",[.9,0,0]);
    sphere(0,[0,0,0],1,[1,0,0],2);
    sphere(1,[.9,0,-3],.1,[0,1,0],0);
    p=pixel();
    check("inside glass total internal reflection is bounded",p[0]===0 && p[1]===0 && p[2]===0,p);
    vec("cam.pos",[0,0,0]);
    vec("uPlane.point",[0,0,-6]);
    vec("uPlane.normal",[0,0,1]);
    vec("uLights[0].position",[2,0,-2]);
    vec("uLights[0].direction",[-.4472136,0,-.8944272]);
    num("uLights[0].cutoff",.5);
    integer("uNumSpheres",0);
    const lit=pixel();
    integer("uNumSpheres",1);
    sphere(0,[1,0,-4],.3,[1,0,0],0);
    const shadow=pixel();
    check("spotlight hard shadow",lit[0]>shadow[0]+10,[lit,shadow]);
    vec("uPlane.point",[0,-100,0]);
    vec("uPlane.normal",[0,1,0]);
    // Normal-incidence glass spheres keep this path analytically straight.
    function glassChain(count) {
        for (let i=0;i<count;i++) sphere(i,[0,0,-2-2*i],.35,[1,0,0],2);
        sphere(count,[0,0,-2-2*count],.3,[0,1,0],0);
        integer("uNumSpheres",count+1);
        vec("uLights[0].direction",[0,0,-1]);
        num("uLights[0].cutoff",-1);
        return pixel();
    }
    const five=glassChain(5), six=glassChain(6);
    check("five glass steps reach surface",five[1]>20 && five[1]>five[0],five);
    check("sixth glass step is terminated",six[0]===0 && six[1]===0 && six[2]===0,six);
    const error=gl.getError();
    check("WebGL error state",error===gl.NO_ERROR,error);
    const report=document.createElement("pre");
    report.id="test-report";
    report.style="position:fixed;inset:20px;background:white;color:black;padding:20px;z-index:10000";
    report.textContent=JSON.stringify(results,null,2);
    document.body.appendChild(report);
    document.getElementById("fps-counter").textContent="Shader tests "+(results.every(r=>r.passed)?"PASS":"FAIL");
    gl.bindVertexArray(null);
    gl.deleteVertexArray(quad.vao);
    gl.deleteBuffer(quad.vbo);
}
