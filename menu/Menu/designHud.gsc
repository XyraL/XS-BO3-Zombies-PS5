createMenuHud()
{
    switch(self.MenuDesign)
    {
        case "Classic":
            self ClassicHud();
            break;
        
        case "Native":
            self NativeHud();
            break;
        
        case "AIO":
            self AIOHud();
            break;
        
        case "Basic":
            self BasicHud();
            break;
        
        default:
            self XyraLHud();
            break;
    }
}

//The look of our Black Ops 2 menus: a dark panel with a line on both sides, title and status on top,
//a solid bar on the chosen row, and our name at the bottom.
XyraLHud()
{
    x = self.menuX;
    y = self.menuY;
    width = self.MenuWidth;

    self.menuUI["background"] = self createRectangle("TOP_LEFT", x, y, width, 300, (0, 0, 0), 3, 0.45, "white");
    self.menuUI["banner"] = self createRectangle("TOP_LEFT", x, (y - 46), width, 366, (0, 0, 0), 2, 0.75, "white");
    self.menuUI["lineLeft"] = self createRectangle("TOP_LEFT", (x - 2), (y - 46), 2, 366, self.MainTheme, 5, 1, "white");
    self.menuUI["lineRight"] = self createRectangle("TOP_LEFT", (x + width), (y - 46), 2, 366, self.MainTheme, 5, 1, "white");
    self.menuUI["separator"] = self createRectangle("TOP_LEFT", x, (y - 2), width, 2, self.MainTheme, 5, 1, "white");
    self.menuUI["bottomLine"] = self createRectangle("TOP_LEFT", x, (y + 300), width, 2, self.MainTheme, 5, 1, "white");
    self.menuUI["scroller"] = self createRectangle("TOP_LEFT", x, y, width, 18, self.MainTheme, 4, 0.9, "white");

    self.menuUI["title"] = self createText("default", 1.5, 7, "", "LEFT", (x + 8), (y - 32), 1, (255, 255, 255));
    self.menuUI["status"] = self createText("default", 1, 7, "Status: ^2" + self.accessLevel + " ^7| ^5" + GetMenuName(), "LEFT", (x + 8), (y - 14), 1, (255, 255, 255));
    self.menuUI["footer"] = self createText("default", 1, 7, "^5" + GetMenuName() + " ^7| PS5", "LEFT", (x + 8), (y + 311), 1, (255, 255, 255));

    if(Is_True(self.OptionCounter))
    {
        self.menuUI["counterSep"] = self createText("default", 1, 7, "/", "CENTER", (x + (width - 16)), (y + 311), 1, (255, 255, 255));
        self.menuUI["cursIndex"] = self createText("default", 1, 7, 0, "RIGHT", (self.menuUI["counterSep"].x - 3), self.menuUI["counterSep"].y, 1, (255, 255, 255));
        self.menuUI["optCount"] = self createText("default", 1, 7, 0, "LEFT", (self.menuUI["counterSep"].x + 3), self.menuUI["counterSep"].y, 1, (255, 255, 255));
    }
}

//Makes the panel, its lines and the name at the bottom fit the height of the options.
XyraLHudFit()
{
    if(self.MenuDesign != GetMenuName() || !IsDefined(self.menuUI) || !IsDefined(self.menuUI["background"]))
        return;

    height = self.menuUI["background"].height + 66;
    bottom = self.menuUI["background"].y + self.menuUI["background"].height;

    if(IsDefined(self.menuUI["banner"]))
        self.menuUI["banner"] SetShaderValues(undefined, undefined, height);

    if(IsDefined(self.menuUI["lineLeft"]))
        self.menuUI["lineLeft"] SetShaderValues(undefined, undefined, height);

    if(IsDefined(self.menuUI["lineRight"]))
    {
        self.menuUI["lineRight"] SetShaderValues(undefined, undefined, height);
        self.menuUI["lineRight"].x = self.menuUI["background"].x + self.menuUI["background"].width;
    }

    if(IsDefined(self.menuUI["bottomLine"]))
        self.menuUI["bottomLine"].y = bottom;

    if(IsDefined(self.menuUI["footer"]))
        self.menuUI["footer"].y = bottom + 11;
}

ClassicHud()
{
    self.menuUI["background"] = self createRectangle("TOP_LEFT", self.menuX, self.menuY, self.MenuWidth, 300, (25, 25, 25), 3, 0.85, "white");
    self.menuUI["banner"] = self createRectangle("TOP_LEFT", (self.menuUI["background"].x - 1), (self.menuUI["background"].y - 13), (self.MenuWidth + 2), (self.menuUI["background"].height + 14), self.MainTheme, 2, 1, "white");
    self.menuUI["scroller"] = self createRectangle("TOP_LEFT", self.menuUI["background"].x, self.menuUI["background"].y, self.MenuWidth, 18, self.MainTheme, 4, 1, "white");

    self.menuUI["title"] = self createText("default", 1.2, 7, "", "LEFT", (self.menuUI["background"].x + 4), (self.menuUI["banner"].y + 6), 1, (255, 255, 255));

    if(Is_True(self.OptionCounter))
    {
        self.menuUI["counterSep"] = self createText("default", 1, 7, "/", "CENTER", (self.menuUI["background"].x + (self.menuUI["background"].width - 16)), self.menuUI["title"].y, 1, (255, 255, 255));
        self.menuUI["cursIndex"] = self createText("default", 1, 7, 0, "RIGHT", (self.menuUI["counterSep"].x - 3), self.menuUI["counterSep"].y, 1, (255, 255, 255));
        self.menuUI["optCount"] = self createText("default", 1, 7, 0, "LEFT", (self.menuUI["counterSep"].x + 3), self.menuUI["counterSep"].y, 1, (255, 255, 255));
    }
}

NativeHud()
{
    self.menuUI["background"] = self createRectangle("TOP_LEFT", self.menuX, self.menuY, self.MenuWidth, 300, (25, 25, 25), 3, 0.45, "white");
    self.menuUI["separator"] = self createRectangle("TOP_LEFT", self.menuUI["background"].x, (self.menuUI["background"].y - 17), self.MenuWidth, 17, (0, 0, 0), 5, 1, "white");
    self.menuUI["banner"] = self createRectangle("TOP_LEFT", self.menuUI["background"].x, (self.menuUI["separator"].y - 38), self.MenuWidth, 38, self.MainTheme, 2, 0.9, "white");
    self.menuUI["scroller"] = self createRectangle("TOP_LEFT", self.menuUI["background"].x, self.menuUI["background"].y, self.MenuWidth, 18, self.MainTheme, 4, 0.7, "white");

    self.menuUI["title"] = self createText("default", 1, 7, "", "LEFT", (self.menuUI["background"].x + 4), ((self.menuUI["separator"].y + (self.menuUI["separator"].height / 2)) - 1), 0.7, (255, 255, 255));
    self.menuUI["menuName"] = self createText("default", 1.6, 7, GetMenuName(), "CENTER", (self.menuUI["background"].x + (self.menuUI["background"].width / 2)), (self.menuUI["banner"].y + (self.menuUI["banner"].height / 2)), 1, (255, 255, 255));

    if(Is_True(self.OptionCounter))
    {
        self.menuUI["counterSep"] = self createText("default", 1, 7, "/", "CENTER", (self.menuUI["background"].x + (self.menuUI["background"].width - 16)), self.menuUI["title"].y, 0.7, (255, 255, 255));
        self.menuUI["cursIndex"] = self createText("default", 1, 7, 0, "RIGHT", (self.menuUI["counterSep"].x - 3), self.menuUI["counterSep"].y, 0.7, (255, 255, 255));
        self.menuUI["optCount"] = self createText("default", 1, 7, 0, "LEFT", (self.menuUI["counterSep"].x + 3), self.menuUI["counterSep"].y, 0.7, (255, 255, 255));
    }
}

AIOHud()
{
    self.menuUI["background"] = self createRectangle("TOP_LEFT", self.menuX, self.menuY, self.MenuWidth, 300, (0, 0, 0), 3, 0.45, "white");
    self.menuUI["separator"] = self createRectangle("TOP_LEFT", self.menuUI["background"].x, (self.menuUI["background"].y - 25), self.MenuWidth, 25, self.MainTheme, 5, 1, "white");
    self.menuUI["bottomLine"] = self createRectangle("TOP_LEFT", self.menuUI["background"].x, (self.menuUI["background"].y + self.menuUI["background"].height), self.MenuWidth, 25, self.MainTheme, 5, 1, "white");
    self.menuUI["backgroundouter"] = self createRectangle("TOP_LEFT", (self.menuUI["background"].x - 2), (self.menuUI["separator"].y - 2), (self.MenuWidth + 4), (4 + (self.menuUI["background"].height + self.menuUI["separator"].height + self.menuUI["bottomLine"].height)), (0, 0, 0), 1, 0.3, "white");
    self.menuUI["scroller"] = self createRectangle("TOP_LEFT", self.menuUI["background"].x, self.menuUI["background"].y, 2, 23, self.MainTheme, 4, 1, "white");

    self.menuUI["title"] = self createText("default", 1.4, 7, "", "LEFT", (self.menuUI["background"].x + 4), (self.menuUI["separator"].y + ((self.menuUI["separator"].height / 2) - 1)), 1, (255, 255, 255));
    self.menuUI["menuName"] = self createText("default", 1.4, 7, "Status: " + self.accessLevel, "LEFT", (self.menuUI["background"].x + 2), (self.menuUI["bottomLine"].y + ((self.menuUI["bottomLine"].height / 2) - 1)), 1, (255, 255, 255));
}

BasicHud()
{
    self.menuUI["background"] = self createRectangle("TOP_LEFT", self.menuX, self.menuY, self.MenuWidth, 300, (0, 0, 0), 3, 0.45, "white");
    self.menuUI["banner"] = self createRectangle("TOP_LEFT", self.menuUI["background"].x, self.menuUI["background"].y, self.MenuWidth, 20, (0, 0, 0), 4, 1, "white");
    self.menuUI["scroller"] = self createRectangle("TOP_LEFT", self.menuUI["background"].x, self.menuUI["background"].y, self.MenuWidth, 18, (0, 0, 0), 4, 1, "white");
    self.menuUI["title"] = self createText("default", 1.4, 7, "", "CENTER", (self.menuUI["background"].x + (self.menuUI["background"].width / 2)), (self.menuUI["background"].y + ((self.menuUI["banner"].height / 2) - 1)), 1, self.MainTheme);
}