#include "inc/include.h"
#include "inc/dmenu.h"
#include "inc/memory.h"

extern NdGame_t ndgame;

// Replace any characters in Input that are invalid as C variable names with an underscore
static void RemoveInvalidCharacters(char Input[])
{
    size_t len = strlen(Input);

    if (*Input == '\0')
    {
        strncpy(Input, "Separator", sizeof("Separator"));
        return;
    }

    for(int i = 0; i < len; i++)
    {
        switch (Input[i])
        {
            //! Lazy
            case ' ': case '-': case ';': case ':': case '.': case '?': case '!': case '(': case ')': case '[': case ']': case '+': case '=': case ',':
                Input[i] = '_';
                break;

            default: 
                Input[i] = Input[i];
                break;
        }
    }
}





typedef struct MiscellaneousScanner_s {
    DMENU_Type_t Type;     // Component "type" (class vPtr)
    char dType[0x40];      // Component Type as String 
    void * EventHandler;   // Component event handler (function ran on each cycle)
    
} MiscScanner_t;

static void PrintMiscScannerContents(MiscScanner_t Scanner[], size_t ScannerCount) {
    kprintf("{\n");
    for (unsigned i = 0; i < ScannerCount; i++)
    {
        kprintf("    .DMENU_Types_%s = (void *) 0x%llX,\n", Scanner[i].dType, Scanner[i].Type);
    }
    kprintf("} {\n");

    for (unsigned i = 0; i < ScannerCount; i++)
    {
        kprintf("    .DMENU_Handlers_%s = (void *) 0x%llX,\n", Scanner[i].dType, Scanner[i].EventHandler);
    }
    kprintf("}\n");
}

// Dumps basic information about the first of each type of dmenu component found from the Dev Menu (iirc the quick menu has nothing unique, so meh)
// Requires the running game to have a populated support table
void DumpMiscComponentInfo() {
    //#
    //## Basic null checks
    //#
    __rerr(ndgame.DevMenu == 0, "Dev Menu group pointer was null")

    //# Load menu group
    dmenu_menu_group_t menuGroup;
    DMENU_LoadMenuGroup(ndgame.DevMenu, &menuGroup);
    __rerr(menuGroup.root_menu == 0, "Provided menu group at 0x%llX has no menus.", ndgame.DevMenu);

    //# Read menu group name, and bitch if that fails
    char MenuGroupName[0x40] = {"Error"};
    __rerr(read_string((const char *) menuGroup.name, MenuGroupName) == -1, "Failed to read menu group name before dumping dmenu component types, aborting.");

    //# In case we haven't finished reversing the current game enough to have DMENU component subclass types saved
    __rerr(ndgame.Types.DMENU_Types_ItemSubmenu == nullptr || ndgame.Types.DMENU_Types_Menu == nullptr, "Support table for the current game has not been fully set. Cannot proceed with dumper.")
    
    

    
    //#
    //## Begin dumper by reading root menu of current menu group
    //#
    echo("Dumping Support info.", MenuGroupName);
    
    dmenu_menu_t menu;
    read_bytes(sizeof(dmenu_menu_t), (byte *) menuGroup.root_menu, (byte *) &menu);
    
    void * pItem = menu.FirstItem;
    __rerr(pItem == 0, "%s %s has no entries (%d). Aborting support info dumper.", DMENU_GetTypeAsString(menu.vPtr), menu.MenuName, pItem)




    //#
    //## General Menu-Crawling Variables
    //#
    int depth = 0;
    dmenu_menu_t * history[0x20]; // surely there's no place with a submenu depth even approaching 32, so this should be more than sufficient in size
    
    char nextIsMenu = 0;
    char newItem = 0;
    
    DMENU_Type_t type;
    dmenu_item_t item;
    const char * dtype;
    
    // Encoded SID of "unknown_type"
    const SID unknownTypeSID = (SID) 0x9E3E4FA85A926262ul;
    



    //#
    //## Component Scanner Variables
    //#
    #define maxComponentCount 0x40
    MiscScanner_t * pCurrComponent; // Scanner ref to avoid having a bunch of if/else statements checking for unknown values.

    //## Basic type checks
    unsigned knownTypeCount = 0;
    MiscScanner_t knownComponents[maxComponentCount] = {0};
    
    unsigned unknownTypeCount = 0;
    MiscScanner_t unknownComponents[maxComponentCount] = {0};




    //#
    //## Main Scanner Loop
    //#
    while(pItem != null)
    {
        //## Read item vPtr/type, skipping it and it's parent menu if it's invalid
        type = (DMENU_Type_t) read_ulong(pItem);
        __errg(type == (void *) -1, _contScannerLoop, "Item @ 0x%llX; Either failed to read item's vptr, or the item was invalid (check errno). Skipping item and it's menu", pItem);
        __errg(type == (void *) 0, _contScannerLoop, "Item @ 0x%llX; Item vPtr/type was null. Skipping item and it's menu", pItem);


        //## Get component vPtr/type at string
        dtype = DMENU_GetTypeAsString(type);

        

        //#
        //## Check current type, saving it if it's not already been found
        //#
        newItem = (char) 1;
        pCurrComponent = nullptr;
        
        if (encode_sid(dtype) == unknownTypeSID)
        {   
            //## Handle UNKNOWN components
            for (int i = 0; i < unknownTypeCount; i++)
            {
                if (unknownComponents[i].Type == type)
                {
                    newItem = (char) 0x0;
                    goto _nextItem;
                }
            }

            if (unknownTypeCount >= maxComponentCount)
            {
                echo("Maximum UNKNOWN component recursion reached!! Skipping item type 0x%llX", type);
                goto _nextItem;
            }


            pCurrComponent = &unknownComponents[unknownTypeCount++];
        }
        else {
            //## Handle KNOWN components
            for (int i = 0; i < knownTypeCount; i++)
            {
                if (knownComponents[i].Type == type)
                {
                    newItem = (char) 0x0;
                    goto _nextItem;
                }
            }

            if (knownTypeCount >= maxComponentCount)
            {
                echo("Maximum KNOWN component recursion reached!! Skipping item type 0x%llX", type);
                goto _nextItem;
            }


            pCurrComponent = &knownComponents[knownTypeCount++];
        }



        //## Set basic scanner struct info
        if (pCurrComponent != nullptr) {
            // Zero current struct
            memset(pCurrComponent, 0, sizeof(MiscScanner_t));

            // Save general component info
            pCurrComponent->Type = type;
            strncpy(pCurrComponent->dType, dtype, sizeof(pCurrComponent->dType));
        }





        
        //#
        //## Read the new item/menu
        //#
    _nextItem:
        if (nextIsMenu)
        {
            bzero(&menu, sizeof(menu));
            DMENU_LoadMenu(pItem, &menu);

            if (newItem && pCurrComponent != nullptr)
            {
                pCurrComponent->EventHandler = menu.Callback;
            }
            


            // Read next item pointer
            pItem = menu.FirstItem;
            nextIsMenu = 0;
        }
        else {
            bzero(&item, sizeof(item));
            DMENU_LoadItem(pItem, &item);

            if (newItem && pCurrComponent != nullptr)
            {
                pCurrComponent->EventHandler = item.EventHandler;
            }

            

            // Handle ItemSubmenu components
            if (DMENU_GetBaseType(pItem) == DMENU_sType_ItemSubmenu)
            {
                pItem = (dmenu_item_t *) item.ReturnBuffer;

                history[++depth] = (dmenu_menu_t *) item.NextItem;
                
                nextIsMenu = 1;
            }
            else {
                pItem = item.NextItem;
                nextIsMenu = 0;
            }
        }
        

        // Return from submenus
        while (pItem == nullptr && depth >= 0)
        {
        _contScannerLoop:
            pItem = history[depth];
            history[depth--] = nullptr;
        
            nextIsMenu = 0;
        }
    }
    #undef maxComponentCount





    //#
    //## Print scanned contents
    //#

    //## Make sure there's anything to print in the first place
    if ((knownTypeCount | unknownTypeCount) == (unsigned) 0)
    {
        echo("\n# Scan finished; nothing found to print, somehow.");
        return;
    }
    echo("\n# Scan finished. Printing scanned contents.");


    //## Print known and/or unknown types
    if (knownTypeCount + unknownTypeCount > (unsigned) 0)
    {
        echo(
            "\n\n"
            "============================================\n"
            "#\n"
            "## Printing %d Known &/or Unknown Types\n"
            "#\n"
            "============================================\n",

            
            knownTypeCount + unknownTypeCount
        );

        if (knownTypeCount > (unsigned) 0)
        {
            echo("Printing %d known types...", knownTypeCount);
            PrintMiscScannerContents(knownComponents, knownTypeCount);
        }
        //## Print unknown types, if there are any
        if (unknownTypeCount > (unsigned) 0)
        {
            echo("Printing %d unknown types...", unknownTypeCount);
            PrintMiscScannerContents(unknownComponents, unknownTypeCount);
        }
    }
    else {

        echo(
            "\n#\n"            
            "## No types to print!!! (How did this happen?)\n"
            "#\n"            
        );
    }


    echo("Finished Support Info");
}








// do_DumpMiscComponentInfo-specific struct
typedef struct supportTableScanner_s {
    DMENU_Type_t Type;     // Component "type" (class vPtr)
    char dType[0x40];      // Component Type as String 
    void * EventHandler;   // Component event handler (function ran on each cycle)
    char ComponentName[0xFF];
    
} supportTableScanner_t;

typedef enum ScannerNameSIDs : unsigned long
{
    Separator = 0x0,
    Jackson                       = 0x117A5A051D638A06,
    ndi                           = 0x213CC31925758172,
    mil_street_see_scan           = 0x639FCA3D906A8765,
    efg_guitar_flashback___       = 0x2E2F38FDA43A1C4E,
    mil_street_start_alley___     = 0xEE78D0F63871EDA8,
    Player_Weapon_Upgrades        = 0x4973E93586AB5D39,
    home___                       = 0x57A03A3717D81A8C,
    Re_play_last_selected_task_10 = 0x6EFB7D8560194852,
    main_menu___                  = 0x70AC0188912E5F36,
    Msg_Con_Scale                 = 0x8E77FF26CD2B26AC,
    Give_Player_Weapon            = 0x911AFF9B4E54453B,
    User                          = 0xA48F81F001B893D2,
    Set_Allocation_Diff_Detection_Marker = 0xB2588361502D39ED,
    Draw_World_Axes               = 0xB395C8699F19AA20,
    Msg_Con_Left_Pad              = 0xC8B17F89F580EAA6,
    FPS_Display_Mode              = 0xD3CCD68F47D972D9,
    PROLOGUE                      = 0xDDF0D537CCA82598,
    Timer0_HH_MM_SS_UU            = 0xEA3F6419BF322512,
    Clear_Msg_Con_Persistent      = 0xEAE27E32AEDA0710,
    Play_next_task                = 0xEF8210605F73C499,
} NameSID_t;

extern const char * DMENU_GetTypeAsString(DMENU_Type_t type);

// DMENU_RunReversingChecks-specific function
static void PrintSupportTable(supportTableScanner_t Scanner[], size_t ScannerCount)
{
    //## Types
    kprintf("{\n"); for (unsigned i = 0; i < ScannerCount; i++)
    {
        kprintf("    DMENU_Types_%s = (DMENU_Type_t) 0x%llX,\n", Scanner[i].dType, Scanner[i].Type);
    }
    kprintf("}\n");

    //## Event Handlers
    kprintf("{\n"); for (unsigned i = 0; i < ScannerCount; i++)
    {
        kprintf("    DMENU_EventHandlers_%s = (void *) 0x%llX,\n", Scanner[i].dType, Scanner[i].EventHandler);
    }
    kprintf("}\n");
}
// Try and determine the component type based on common item names
static char GuessItemTypeFromCommonName(DMENU_Type_t Type, const char * ItemName, char * dType)
{
    typedef struct {
        const SID SID;
        const char * dType;
        DMENU_Type_t * Type;

    } typeCheck_t;

    typeCheck_t TypeChecks[DMENU_ComponentTypeCount] =
    {
        { Draw_World_Axes, "ToggleItem", &ndgame.Types.DMENU_Types_ToggleItem },
        { Separator, "SeparatorItem", &ndgame.Types.DMENU_Types_SeparatorItem },
        { FPS_Display_Mode, "StringListItem", &ndgame.Types.DMENU_Types_StringListItem },
        { Msg_Con_Left_Pad, "DecimalItem", &ndgame.Types.DMENU_Types_DecimalItem },
        { Msg_Con_Scale, "FloatItem", &ndgame.Types.DMENU_Types_FloatItem },
        { Clear_Msg_Con_Persistent, "ExecItem", &ndgame.Types.DMENU_Types_ExecItem },
        { User, "UserItem", &ndgame.Types.DMENU_Types_UserItem },
        { Set_Allocation_Diff_Detection_Marker, "AltExecItem", &ndgame.Types.DMENU_Types_AltExecItem },
        { Timer0_HH_MM_SS_UU, "TimerItem", &ndgame.Types.DMENU_Types_TimerItem },
        { Give_Player_Weapon, "DynMenu", &ndgame.Types.DMENU_Types_DynMenu },
        { Player_Weapon_Upgrades, "WeaponUpgradesMenu", &ndgame.Types.DMENU_Types_WeaponUpgradesMenu },
        { Jackson, "StringItem", &ndgame.Types.DMENU_Types_StringItem },
        { PROLOGUE, "StringItem", &ndgame.Types.DMENU_Types_StringItem },
        { main_menu___, "TaskItemSubmenu", &ndgame.Types.DMENU_Types_TaskItemSubmenu },
        { home___, "TaskItemSubmenu", &ndgame.Types.DMENU_Types_TaskItemSubmenu },
        { efg_guitar_flashback___, "SubnodeTaskItemSubmenu", &ndgame.Types.DMENU_Types_SubnodeTaskItemSubmenu },
        { mil_street_start_alley___, "SubnodeTaskItemSubmenu", &ndgame.Types.DMENU_Types_SubnodeTaskItemSubmenu },
        { ndi, "TaskItem", &ndgame.Types.DMENU_Types_TaskItem },
        { mil_street_see_scan, "TaskItem", &ndgame.Types.DMENU_Types_TaskItem },
        { Play_next_task, "CheckpointItem", &ndgame.Types.DMENU_Types_CheckpointItem },
        { Re_play_last_selected_task_10, "TaskHistoryItem", &ndgame.Types.DMENU_Types_TaskHistoryItem },
    };

    static size_t amountFound = 0;
    static char DuplicateAvoidance[DMENU_ComponentTypeCount]; // Bools for keeping track of which types have already been discovered

    if (amountFound >= DMENU_ComponentTypeCount)
    {
        #if VERBOSITY > 1
        echo("All DMENU::Component subtypes have been discovered already, returning kill value for scanner loop");    
        #endif
        return -1;
    }


    SID NameSID = encode_sid(ItemName);
    for(int i = 0; i < DMENU_ComponentTypeCount; i++)
    {
        if (NameSID == TypeChecks[i].SID && DuplicateAvoidance[i] == 0)
        {
            strncpy(dType, TypeChecks[i].dType, 0x40);
            *TypeChecks[i].Type = Type;
            DuplicateAvoidance[i] = 1;
            ++amountFound;
            #if VERBOSITY > 1
            echo("Discovered DMENU::Component subtype %s (0x%llX)", TypeChecks[i].dType, Type);    
            #endif
            return 0;
        }
    }

    strncpy(dType, "unknown_type", 0x40);
    return 1;
} 
// Attempt to dump required addresses for dmenu support in the running title
void DumpSupportTable()
{
#pragma region
    //#
    //## Local Variables
    //#

    //## General Menu-Crawling Variables
    int depth = 0;
    dmenu_menu_t * history[0x20]; // surely there's no place with a submenu depth even approaching 32, so this should be more than sufficient in size
    
    long ret;
    char nextIsMenu = 0;
    char newItem = 0;
    char ComponentName[0xFF];
    char dtype[0x40];
    
    DMENU_Type_t type;
    dmenu_item_t item;
    
    //## Component Scanner Variables
    #define maxTypeCount 0x20
    unsigned currTypeCount = 0;

    supportTableScanner_t * pCurrComponent; // Scanner ref to avoid having a bunch of if/else statements checking for unknown values.
    supportTableScanner_t components[maxTypeCount] = {0}; // Basic type checks

    int TaskMenuDepth = -1;




    //#
    //## Begin dumper
    //#
    
    //## Make sure the menu base pointer pointers have been added
    if (ndgame.DevMenu == 0)
    {
        echo("menu group addresses not yet added, dumbass");
        return;
    }

    //#
    //## MenuGroup
    //#
    dmenu_menu_group_t menuGroup;
    DMENU_LoadMenuGroup(ndgame.DevMenu, &menuGroup);
    __rerr(menuGroup.root_menu == 0, "Provided menu group (0x%llX) has no menus.", ndgame.DevMenu)
    
    pCurrComponent = &components[currTypeCount++];

    ndgame.Types.DMENU_Types_MenuGroup = menuGroup.vptr;
    pCurrComponent->Type = menuGroup.vptr;
    strncpy((char *) pCurrComponent->dType, "MenuGroup", sizeof(pCurrComponent->dType));
    __rerr(read_string((const char *) menuGroup.name, pCurrComponent->ComponentName) == -1, "Failed to read menu group name before dumping menu entries, aborting.");
    


    //#
    //## Menu
    //#
    dmenu_menu_t menu;
    DMENU_LoadMenu(menuGroup.root_menu, &menu);
    pCurrComponent = &components[currTypeCount++];

    ndgame.Types.DMENU_Types_Menu = menu.vPtr;
    pCurrComponent->Type = menu.vPtr;
    strncpy((char *) pCurrComponent->dType, "Menu", sizeof(pCurrComponent->dType));
    __rerr(read_string((const char *) menu.pMenuName, pCurrComponent->ComponentName) == -1, "Failed to read root menu name before dumping menu entries, aborting.");

    void * pItem = menu.FirstItem;
    __rerr(pItem == nullptr, "Menu %s has no entries. Aborting.", menu.MenuName)
    


    //#
    //## ItemSubmenu (But check for it before proceeding)
    //#
    pCurrComponent = &components[currTypeCount++];

    // Read the component name to check it's item text for an ellipsis
    __rerr(read_string((char *) read_ulong((unsigned long *) &((dmenu_item_t *)pItem)->pItemText), pCurrComponent->ComponentName) == -1, "Failed to read root menu name before dumping menu entries, aborting.");
    
    // Check for the ellipsis
    size_t nameChkLen = strnlen(pCurrComponent->ComponentName, 0xFF);
    __rerr(strncmp(pCurrComponent->ComponentName + (nameChkLen - 3), "...", 4), "First item of a menu group's root menu must be an item submenu (DMENU::ItemSubmenu).")

    history[++depth] =     (dmenu_menu_t *) read_ulong((unsigned long *) &((dmenu_item_t *) pItem)->NextItem);
    pCurrComponent->Type = (DMENU_Type_t)   read_ulong((unsigned long *) pItem);

    ndgame.Types.DMENU_Types_ItemSubmenu = pCurrComponent->Type;

    strncpy((char *) pCurrComponent->dType, "ItemSubmenu", sizeof(pCurrComponent->dType));
    
    pItem = (dmenu_item_t *) read_ulong(&((dmenu_item_t *) pItem)->ReturnBuffer);
    nextIsMenu = 1;
#pragma endregion




    //#
    //## Main Scanner Loop
    //#
#if VERBOSITY > 0
    echo("Scanner loop START");
    int progTrack = 0;
#endif
    while(pItem != null)
    {
        //## Read item vPtr/type, skipping it and it's parent menu if it's invalid
        type = (DMENU_Type_t) read_ulong(pItem);
        __errg(type == (void *) -1,  _contScannerLoop, "Item @ 0x%llX; Either failed to read item's vptr, or the item was invalid (check errno). Skipping item and it's menu", pItem);
        __errg(type == (void *)  0, _contScannerLoop, "Item @ 0x%llX; Item vPtr/type was null. Skipping item and it's menu", pItem);
        
        #if VERBOSITY > 0
        progTrack++;
        if (progTrack && progTrack % 500 == 0) {
            echo("%d/%d types found after %d items...", currTypeCount, DMENU_ComponentTypeCount, progTrack);
        }
        #endif

        //#
        //## Check current type, saving it if it's not already been found
        //#
        newItem = 0;
        pCurrComponent = nullptr;

        ret = (long) read_ulong((unsigned long *) &((dmenu_item_t *) pItem)->pItemText);
        if (ret != 0)
        {
            read_string((const char *) ret, ComponentName);
        }



        newItem = GuessItemTypeFromCommonName(type, ComponentName, dtype);
        if (newItem == -1)
        {   // Break if all DMENU::Component subtypes have been found
            break;
        }

        
        if (!newItem) {
            for (int i = 0; i < currTypeCount; i++) {
                if (components[i].Type == type) {
                    goto _nextItem;
                }
            }
            newItem = 1;
        }
        else goto _nextItem;


        __rerr(currTypeCount >= maxTypeCount, "Maximum component recursion reached!! Increase value beyond 0x%ld to proceed", maxTypeCount)


        // I'm Lazily leaving this pointer usage intact so the code's prettier
        pCurrComponent = &components[currTypeCount++];


        // Zero current struct
        memset(pCurrComponent, 0, sizeof(supportTableScanner_t));

        // Save general component info
        pCurrComponent->Type = type;
        strncpy(pCurrComponent->ComponentName, ComponentName, sizeof(pCurrComponent->ComponentName));
        strncpy(pCurrComponent->dType, dtype, sizeof(pCurrComponent->dType));


        
        //#
        //## Read the new item/menu
        //#
    _nextItem:
        if (nextIsMenu)
        {
            bzero(&menu, sizeof(menu));
            DMENU_LoadMenu(pItem, &menu);

            if (newItem && pCurrComponent != nullptr)
            {
                pCurrComponent->EventHandler = nullptr;
                if (TaskMenuDepth == -1 && !strncmp(pCurrComponent->ComponentName, "Play Task", sizeof("Play Task")))
                {
                    TaskMenuDepth = depth;
                }
            }
            


            // Read next item pointer
            pItem = menu.FirstItem;
            nextIsMenu = 0;
        }
        else {
            bzero(&item, sizeof(item));
            DMENU_LoadItem(pItem, &item);

            if (newItem && pCurrComponent != nullptr)
            {
                pCurrComponent->EventHandler = item.EventHandler;
            }

            

            // Handle ItemSubmenu components
            if (DMENU_GetBaseType(type) == DMENU_sType_ItemSubmenu)
            {
                pItem = (dmenu_item_t *) item.ReturnBuffer;

                history[++depth] = (dmenu_menu_t *) item.NextItem;
                
                nextIsMenu = 1;
            }
            else {
                pItem = item.NextItem;
                nextIsMenu = 0;
            }
        }
        

        // Return from submenus
        while (pItem == nullptr && depth >= 0)
        {
        _contScannerLoop:
            pItem = history[depth];
            history[depth--] = nullptr;
        
            nextIsMenu = 0;
        }
    }
    #undef maxComponentCount





    //#
    //## Print scanned contents
    //#
    if (currTypeCount != DMENU_ComponentTypeCount) {
        echo("\n Scan finished, but %d types are left undiscovered. Printing incomplete support table", DMENU_ComponentTypeCount - currTypeCount);
    }
    else{
        echo("\n# Scan finished. Printing support table.");
    }

    echo(
        "=====================================\n"
        "#                                   #\n"
        "## Printing %d/%d Discovered Types ##\n"
        "#                                   #\n"
        "=====================================\n",
        
        currTypeCount, DMENU_ComponentTypeCount
    );

    PrintSupportTable(components, currTypeCount);

    echo("Support table dump finsished\n");
}



