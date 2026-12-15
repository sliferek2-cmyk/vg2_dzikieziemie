'use strict';
const {contextBridge,ipcRenderer}=require('electron');
contextBridge.exposeInMainWorld('desktopGame',{
 play:(mode,ip,quality)=>ipcRenderer.invoke('play',mode,ip,quality),
 home:()=>ipcRenderer.invoke('menu'),quit:()=>ipcRenderer.invoke('quit'),
 api:(route,body,token)=>ipcRenderer.invoke('game-api',route,body,token),
 addresses:()=>ipcRenderer.invoke('addresses')
});
