// SPDX-License-Identifier: GPL-3.0-only
import {core} from './core.mjs';
function selfTest(core){
 let passed=0;const eq=(a,b)=>{if(a!==b)throw Error("Expected "+b+" got "+a);passed++};const bad=(s)=>{let ok=false;try{core.run(s)}catch{ok=true}eq(ok,true)};
 eq(core.run('<".... . .-.. .-.. ---">;'),"HELLO");
 eq(core.run('<text("Xin chào Việt Nam")>;'),"Xin chào Việt Nam");
 eq(core.run('let a=5+3; let b=a*2; let c=b-4; <c/2>;'),"6");
 eq(core.run('<2+3*4>; <(2+3)*4>; <-7/2>;'),"14\n20\n-3");
 eq(core.run('<bt("+-0")>; <digits(-6)>;'),"6\n-+0");
 eq(core.run('<ring27(-1)>; <ring108(-1)>; <phase(107,1,1)>;'),"26\n107\n1");
 eq(core.run('<dot(vec(1,0,-1),vec(5,3,2))>; <activate(-8)>; <rotate(vec(1,2,3),-1)>;'),"3\n-1\n[3, 1, 2]");
 eq(core.run('<morse("... --- ... / .----")>;'),"SOS 1");
 for(let i=-1000n;i<=1000n;i++)eq(core.fromBT(core.balanced(i)),i);
 for(let i=0;i<27;i++)eq(core.run(`<pack(unpack(${i}))>;`),String(i));
 for(let a=0;a<4;a++)for(let b=0;b<27;b++){let v=Number(core.run(`<crt(${a},${b})>;`));eq(v%4,a);eq(v%27,b)}
 for(const s of ['<x>;','let x=1; let x=text("a");','<1/0>;','<trit(2)>;','<pack("++")>;','<unpack(27)>;','<dot(vec(2),vec(3))>;','<dot(vec(1),vec())>;','<bt("bad")>;','<"........">;','<text("x")+1>;','<foo(1)>;','<9223372036854775807+1>;','<1','<vec("x")>;','<crt(4,1)>;','<constructor(1)>;'])bad(s);
 return passed;
}
console.log('PASS '+selfTest(core)+' assertions');
