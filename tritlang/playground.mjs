import {core} from './core.mjs';
const src=document.getElementById('src'),out=document.getElementById('out');
const demo="// TritLang v0.1 — ví dụ tổng hợp\n<\".... . .-.. .-.. ---\">;\n<text(\"Xin chào Việt Nam!\")>;\nlet x = bt(\"+-0\");\nlet y = x * 2;\n<y>;\n<digits(y)>;\n<pack(\"+-0\")>;\n<ring27(-1)>;\n<phase(107, 1, 1)>;\n<crt(2, 5)>;\nlet w = vec(1, 0, -1);\nlet v = vec(5, 3, 2);\n<dot(w, v)>;\n<activate(dot(w, v))>;\n<rotate(v, 1)>;\n";
function run(showIR=false){try{const ir=core.compile(src.value);out.textContent=showIR?JSON.stringify(ir,null,2):core.execute(ir)||'(Không có đầu ra)'}catch(e){out.textContent='Lỗi: '+e.message}}
document.getElementById('run').addEventListener('click',()=>run());
document.getElementById('ir').addEventListener('click',()=>run(true));
document.getElementById('reset').addEventListener('click',()=>{src.value=demo;run()});
src.value=demo;run();
