PopulateAllPlayerOptions(menu)
{
    switch(menu)
    {
        case "All Players":
            self addMenu("All Players Menu");
                self addOpt("Verification", ::newMenu, "All Players Verification");
                self addOptSlider("Teleport", ::AllPlayersTeleport, Array("Self", "Crosshairs", "Sky"));
                self addOpt("Model Manipulation", ::newMenu, "All Players Model Manipulation");
                self addOptBool(AllClientsGodModeCheck(), "God Mode", ::AllClientsGodMode);
                self addOpt("Send Message", ::Keyboard, ::MessageAllPlayers);
                self addOpt("Revive", ::AllPlayersFunction, ::PlayerRevive);
                self addOpt("Respawn", ::AllPlayersFunction, ::ServerRespawnPlayer);
            break;
        
        case "All Players Verification":
            self addMenu("Verification");

                for(a = 1; a < (GetAccessLevels().size - 2); a++)
                    self addOpt(GetAccessLevels()[a], ::SetVerificationAllPlayers, a, true);
            break;
        
        case "All Players Model Manipulation":
            self addMenu("Model Manipulation");
                
                if(IsDefined(level.menu_models) && level.menu_models.size)
                {
                    self addOpt("Reset", ::AllPlayersFunction, ::ResetPlayerModel);
                    self addOpt("");

                    for(a = 0; a < level.menu_models.size; a++)
                        self addOpt(CleanString(level.menu_models[a]), ::AllPlayersFunction, ::SetPlayerModel, level.menu_models[a]);
                }
            break;
        
    }
}

AllPlayersFunction(fnc, param, param2)
{
    if(!IsDefined(fnc))
        return;
    
    foreach(player in level.players)
    {
        if(player IsHost() || player isDeveloper())
            continue;
        
        if(IsDefined(param2))
            self thread [[ fnc ]](param, param2, player);
        else if(IsDefined(param))
            self thread [[ fnc ]](param, player);
        else
            self thread [[ fnc ]](player);
    }
}

AllPlayersTeleport(origin)
{
    switch(origin)
    {
        case "Sky":
            foreach(player in level.players)
            {
                if(!player IsHost() && !player isDeveloper() && player != self)
                    player SetOrigin(player.origin + (0, 0, 35000));
            }
            break;
        
        case "Crosshairs":
            foreach(player in level.players)
            {
                if(!player IsHost() && !player isDeveloper() && player != self)
                    player SetOrigin(self TraceBullet());
            }
            break;
        
        case "Self":
            foreach(player in level.players)
            {
                if(!player IsHost() && !player isDeveloper() && player != self)
                    player SetOrigin(self.origin);
            }
            break;
        
        default:
            break;
    }
}

AllClientsGodModeCheck()
{
    foreach(player in level.players)
    {
        if(!Is_True(player.playerGodmode))
            return false;
    }
    
    return true;
}

AllClientsGodMode()
{
    if(!AllClientsGodModeCheck())
    {
        foreach(player in level.players)
        {
            if(!Is_True(player.playerGodmode))
                Godmode(player);
        }
    }
    else
    {
        foreach(player in level.players)
        {
            if(Is_True(player.playerGodmode))
                Godmode(player);
        }
    }
}

MessageAllPlayers(msg)
{
    foreach(player in level.players)
    {
        if(player == self)
            continue;
        
        player iPrintlnBold("^2" + CleanName(self getName()) + ": ^7" + msg);
    }
}