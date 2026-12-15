/* Dependency-free inventory and container rules shared by browser and LAN authority. */
(function(root){'use strict';
const R=typeof module!=='undefined'&&module.exports?require('./processing.js'):root.Processing;
const WEIGHTS={...R.WEIGHTS,iron:22,copper:19,sand:8,wood:25,bark:3,stick:2,leaf:1,stone:15,fiber:2,seed:1,food:4,egg:3,coin:1,tool:20,clay:12,grain0:3,grain1:3,grain2:3,grain3:3};
const PACK_LIMIT=600, STORE_LIMIT=2400;
/** Empty item ledger; weights are integers in tenths of a kilogram. */
function empty(){return Object.fromEntries(Object.keys(WEIGHTS).map(k=>[k,0]));}
/** Check a quantity map against the known item catalog and integer bounds. */
function valid(items){return !!items&&typeof items==='object'&&!Array.isArray(items)&&Object.entries(items).every(([k,n])=>Object.hasOwn(WEIGHTS,k)&&Number.isSafeInteger(n)&&n>=0&&n<=1000000);}
/** Calculate the exact integer weight of a ledger or cargo. */
function weight(items){return Object.entries(items||{}).reduce((sum,[k,n])=>sum+(WEIGHTS[k]||0)*n,0);}
/** Normalize legacy typed cargo into the item ledger, preserving quality. */
function cargo(p){if(!p)return {};return p.items?{...p.items}:{[p.kind==='grain'?'grain'+p.grade:p.kind]:p.amount};}
/** Determine if a ledger contains the complete requested bundle. */
function has(source,items){return valid(items)&&Object.entries(items).every(([k,n])=>(source[k]||0)>=n);}
/** Determine if a bundle can fit without exceeding a container capacity. */
function fits(target,items,limit){return valid(items)&&weight(target)+weight(items)<=limit;}
/** Deposit a complete bundle or leave the destination unchanged. */
function add(target,items,limit){if(!fits(target,items,limit))return false;for(const [k,n] of Object.entries(items))target[k]=(target[k]||0)+n;return true;}
/** Remove a complete bundle or leave the source unchanged. */
function remove(source,items){if(!has(source,items))return false;for(const [k,n] of Object.entries(items))source[k]-=n;return true;}
/** Transfer atomically; rejected transfers never destroy or duplicate resources. */
function transfer(source,target,items,limit){if(source===target||!has(source,items)||!fits(target,items,limit))return false;remove(source,items);add(target,items,limit);return true;}
/** Merge item counts without changing the original ledgers. */
function aggregate(ledgers){const result=empty();for(const ledger of ledgers)for(const k of Object.keys(WEIGHTS))result[k]+=ledger[k]||0;return result;}
const api={WEIGHTS,PACK_LIMIT,STORE_LIMIT,empty,valid,weight,cargo,has,fits,add,remove,transfer,aggregate};if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.Logistics=api;
})(typeof globalThis!=='undefined'?globalThis:this);
