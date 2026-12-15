"""Shared browser fixture for explicit, deterministic movement to an action target."""


def walk_to(page, x, y):
    """Use actual single-step authority commands, not automatic action routing or teleportation."""
    result = page.evaluate("""([x,y])=>{const a=me();if(G.actionRangeError(state,a,x,y)){const path=G.pathfind(state,a,x,y,true);if(!path)return 'No approach';for(const step of path){const error=G.command(state,playerId,{type:'move',...step});if(error)return error;for(let i=0;i<20&&a.path.length;i++)G.tick(state,.1);}}view.camera(a);view.dirty=true;refresh(true);return G.actionRangeError(state,a,x,y)}""", [x,y])
    assert not result, result
