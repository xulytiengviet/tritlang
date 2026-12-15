// SPDX-License-Identifier: GPL-3.0-only
// Verify the exact user-supplied converter against the checked-in aliases.
import fs from "node:fs";
import path from "node:path";
import crypto from "node:crypto";
import {createRequire} from "node:module";
import {fileURLToPath} from "node:url";
const file=process.argv[2];if(!file)throw Error("node verify.mjs /path/to/converter.js");
const data=JSON.parse(fs.readFileSync(new URL("./aliases.json",import.meta.url),"utf8"));
const hash=crypto.createHash("sha256").update(fs.readFileSync(file)).digest("hex");if(hash!==data.sha256)throw Error("Converter hash mismatch");
const c=createRequire(import.meta.url)(path.resolve(file));if(c.VERSION!==data.converter||!c.selfTest().ok)throw Error("Converter audit failed");
const header=fs.readFileSync(new URL("../src/cvnss_aliases.h",import.meta.url),"utf8");
for(const scope of ["dsl","cli"]){const group=data.entries.filter(e=>e.scope===scope),seen=new Set(),english=new Set(group.map(e=>e.english));for(const e of group){const expected=c.fromCqn(e.cqn).cvss.replaceAll(" ","_");if(expected!==e.cvnss||seen.has(expected)||english.has(expected)||!/^[a-z][a-z0-9_]*$/.test(expected))throw Error(JSON.stringify(e));seen.add(expected);if(!header.includes('{"'+expected+'","'+e.english+'"}'))throw Error("Header mismatch");}}
console.log("PASS "+data.entries.length+" CVNSS aliases, converter selfTest="+c.selfTest().tests);
