'use strict';
const fs=require('node:fs'),path=require('node:path'),{createRequire}=require('node:module');
const destination=path.resolve(process.argv[2]||'tools/native-ui-build/zlplay-native-prototype_artefacts/Release/runtime/node_modules');
const copied=new Map();
function copy(name,from){const sourceJson=createRequire(from).resolve(name+'/package.json'),pkg=JSON.parse(fs.readFileSync(sourceJson,'utf8'));if(copied.has(name)){if(copied.get(name)!==pkg.version)throw Error('Conflicting helper dependency: '+name);return;}copied.set(name,pkg.version);const root=path.dirname(sourceJson),target=path.join(destination,name);fs.mkdirSync(path.dirname(target),{recursive:true});fs.cpSync(root,target,{recursive:true,filter:file=>path.basename(file)!=='node_modules'});for(const dependency of Object.keys(pkg.dependencies||{}))copy(dependency,sourceJson);}
copy('qrcode',path.resolve('package.json'));
fs.writeFileSync(path.join(destination,'DEPENDENCIES.json'),JSON.stringify(Object.fromEntries(copied),null,2)+'\n');
