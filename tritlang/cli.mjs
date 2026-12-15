// SPDX-License-Identifier: GPL-3.0-only
import {readFileSync} from 'node:fs';
import {core} from './core.mjs';
try {
 const [file,flag,...rest]=process.argv.slice(2);
 if(!file||rest.length||(flag!==undefined&&flag!=='--ir'))throw Error('Usage: node tritlang/cli.mjs file.trit [--ir]');
 const ir=core.compile(readFileSync(file,'utf8'));
 console.log(flag==='--ir'?JSON.stringify(ir,null,2):core.execute(ir));
}catch(e){console.error(e.message);process.exitCode=1}
