// XyraLScripts: small helpers for version 01.00.
XS_DvarInt(name, other)
{
    text = GetDvarString(name);
    if(!IsDefined(text) || text == "")
        return other;
    return Int(text);
}

XS_DvarFloat(name, other)
{
    text = GetDvarString(name);
    if(!IsDefined(text) || text == "")
        return other;
    return Float(text);
}

//Pieces of the game's own scripts that 01.00 doesn't have, or that aren't proven to be there.
XS_AllPerks()
{
    foreach(perk in GetArrayKeys(level._custom_perks))
    {
        if(!self HasPerk(perk))
            self zm_perks::give_perk(perk, false);
    }
}

XS_HitMarker()
{
    if(!IsDefined(self.hud_damagefeedback))
        return;

    self.hud_damagefeedback SetShader("damage_feedback", 24, 48);
    self.hud_damagefeedback.alpha = 1;
    self.hud_damagefeedback FadeOverTime(1);
    self.hud_damagefeedback.alpha = 0;
}

XS_ForceAttachments(weapon)
{
    if(IsDefined(level.zombie_weapons) && IsDefined(level.zombie_weapons[weapon]) && IsDefined(level.zombie_weapons[weapon].force_attachments))
        return level.zombie_weapons[weapon].force_attachments;
    return [];
}

XS_DamageCallbacks(mod, hit_location, hit_origin, player, amount, weapon, direction_vec, tagname, modelname, partname, dflags, inflictor, chargelevel)
{
    if(!IsDefined(level.zombie_damage_callbacks))
        return false;

    for(a = 0; a < level.zombie_damage_callbacks.size; a++)
    {
        if(self [[ level.zombie_damage_callbacks[a] ]](mod, hit_location, hit_origin, player, amount, weapon, direction_vec, tagname, modelname, partname, dflags, inflictor, chargelevel))
            return true;
    }
    return false;
}

XS_Ragdoll(force)
{
    if(!IsDefined(self))
        return;

    self StartRagdoll();
    self LaunchRagdoll(force);
}

XS_DoorSolid(time)
{
    self endon("death");
    wait time;

    if(IsDefined(self))
        self Solid();
}

XS_BreakBarriers()
{
    foreach(window in level.exterior_goals)
    {
        if(!IsDefined(window) || !IsDefined(window.zbarrier))
            continue;

        for(a = 0; a < window.zbarrier GetNumZBarrierPieces(); a++)
            window.zbarrier SetZBarrierPieceState(a, "opening");

        if(IsDefined(window.clip))
            window.clip NotSolid();
    }
}

XS_TakePart(piece)
{
    self iPrintlnBold("^1Not Ready: ^7Parts Are Not In This Version");
}

//Closes the menu, lets the game take a breath, then opens it again. No buttons in between.
XS_ReopenMenu()
{
    self endon("disconnect");

    self closeMenu1();
    self.DisableMenuControls = true;
    wait 0.2;
    self openMenu1(false);
    wait 0.1;
    self.DisableMenuControls = undefined;
}
