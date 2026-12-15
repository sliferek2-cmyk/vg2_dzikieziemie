'use strict';
const {contextBridge,ipcRenderer}=require('electron');
contextBridge.exposeInMainWorld('desktopGame',{
 display:(action,mode,resolution)=>ipcRenderer.invoke('display',action,mode,resolution),
 onDisplay:callback=>ipcRenderer.on('display-change',(_,value)=>callback(value)),
 play:(mode,ip,quality)=>ipcRenderer.invoke('play',mode,ip,quality),
 home:()=>ipcRenderer.invoke('menu'),quit:()=>ipcRenderer.invoke('quit'),
 api:(route,body,token)=>ipcRenderer.invoke('game-api',route,body,token),
 updates:(action,value)=>ipcRenderer.invoke("updates",action,value),
 mods:(action,key,quality)=>ipcRenderer.invoke('mods',action,key,quality),
 report:data=>ipcRenderer.invoke('report',data),
 reports:()=>ipcRenderer.invoke('reports'),
 addresses:()=>ipcRenderer.invoke('addresses')
});
