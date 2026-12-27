PopulatePlayerOptions(menu, player)
{
    switch(menu)
    {
        case "Options":
            submenus = Array("Verification", "Basic Scripts", "Teleport Menu", "Weaponry", "Bullet Menu", "Fun Scripts", "Model Manipulation", "Aimbot Menu", "Model Attachment");
            
            self addMenu("[^2" + player.accessLevel + "^7]" + CleanName(player getName()));

                for(a = 0; a < submenus.size; a++)
                    self addOpt(submenus[a], ::newMenu, submenus[a]);

                self addOpt("Send Message", ::Keyboard, ::MessagePlayer, player);
            break;
        
        case "Verification":
            self addMenu(menu);
                self addOpt("Save Verification", ::SavePlayerVerification, player);

                for(a = 1; a < (GetAccessLevels().size - 2); a++)
                    self addOptBool((player getVerification() == a), GetAccessLevels()[a], ::setVerification, a, player, true);
            break;
        
        case "Model Attachment":
            if(!IsDefined(self.playerAttachBone))
                self.playerAttachBone = "j_head";

            self addMenu(menu);
                
                if(IsDefined(level.menu_models) && level.menu_models.size)
                {
                    self addOptSlider("Tag", ::PlayerAttachmentBone, Array("j_head", "j_neck", "j_spine4", "j_spinelower", "j_mainroot", "pelvis", "j_ankle_ri", "j_ankle_le"));
                    self addOpt("Detach All", ::PlayerDetachModels, player);
                    self addOpt("");

                    for(a = 0; a < level.menu_models.size; a++)
                    {
                        if(level.menu_models[a] != "defaultactor") //Attaching the defaultactor to a player can cause a crash.
                            self addOpt(CleanString(level.menu_models[a]), ::PlayerModelAttachment, level.menu_models[a], player);
                    }
                }
            break;
        
    }
}

//Miscellaneous Player Scripts
MessagePlayer(msg, player)
{
    player iPrintlnBold("^2" + CleanName(self getName()) + ": ^7" + msg);
}

//Model Attachment Functions
PlayerAttachmentBone(tag)
{
    self.playerAttachBone = tag;
}

PlayerModelAttachment(model, player)
{
    if(!IsDefined(player.ModelAttachment))
        player.ModelAttachment = [];

    player.ModelAttachment[player.ModelAttachment.size] = model + ";" + self.playerAttachBone;
    player Attach(model, self.playerAttachBone, true);
}

PlayerDetachModels(player)
{
    if(!IsDefined(player.ModelAttachment) || IsDefined(player.ModelAttachment) && !player.ModelAttachment.size)
        return self iPrintlnBold("^1ERROR: ^7No Attached Models Found");
    
    for(a = 0; a < player.ModelAttachment.size; a++)
    {
        attach = StrTok(player.ModelAttachment[a], ";");
        player Detach(attach[0], attach[1]);
    }

    player.ModelAttachment = undefined;
}


