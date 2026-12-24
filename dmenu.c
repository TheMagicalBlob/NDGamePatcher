#include "inc/include.h"
#include "inc/dmenu.h"
#include "inc/memory.h"
#include "inc/proc.h"

extern NdGame_t ndgame;




// Read the vPtr at the start of the provided item, and return the simple type of the option to simplify type checks (i.e. checking for DMENU_sType_Item rather than 14 different types)
DMENU_sType_t DMENU_GetBaseType(DMENU_Type_t Type)
{
    if (Type == ndgame.Types.DMENU_Types_MenuGroup)
        return DMENU_sType_MenuGroup;
    
    if (Type == ndgame.Types.DMENU_Types_Menu ||
        Type == ndgame.Types.DMENU_Types_DynMenu ||
        Type == ndgame.Types.DMENU_Types_WeaponUpgradesMenu)
        return DMENU_sType_Menu;

    if (Type == ndgame.Types.DMENU_Types_ItemSubmenu ||
        Type == ndgame.Types.DMENU_Types_TaskItemSubmenu ||
        Type == ndgame.Types.DMENU_Types_SubnodeTaskItemSubmenu)
        return DMENU_sType_ItemSubmenu;

    if (Type == ndgame.Types.DMENU_Types_BaseComponent ||
        Type == ndgame.Types.DMENU_Types_SeparatorItem ||
        Type == ndgame.Types.DMENU_Types_ToggleItem ||
        Type == ndgame.Types.DMENU_Types_ExecItem ||
        Type == ndgame.Types.DMENU_Types_AltExecItem ||
        Type == ndgame.Types.DMENU_Types_StringItem ||
        Type == ndgame.Types.DMENU_Types_StringListItem ||
        Type == ndgame.Types.DMENU_Types_DecimalItem ||
        Type == ndgame.Types.DMENU_Types_TaskHistoryItem ||
        Type == ndgame.Types.DMENU_Types_TaskItem ||
        Type == ndgame.Types.DMENU_Types_UserItem ||
        Type == ndgame.Types.DMENU_Types_TimerItem ||
        Type == ndgame.Types.DMENU_Types_CheckpointItem ||
        Type == ndgame.Types.DMENU_Types_FloatItem)
        return DMENU_sType_Item;


    return -1;
}








// [DEBUG-ONLY] Convert the name of the provided vptr to it's string representation, without the prefixed the game id and type name (assuming I haven't removed the latter)
const char * DMENU_GetTypeAsString(DMENU_Type_t type)
{
    static char return_string[0x20];
    memset(return_string, 0, sizeof(return_string));
    strncpy(return_string, "unknown_type", strlen("unknown_type"));
    
    const char * names[DMENU_ComponentTypeCount] = 
    {
        "MenuGroup",
        "Menu",
        "DynMenu",
        "WeaponUpgradesMenu",
        "ItemSubmenu",
        "TaskItemSubmenu",
        "SubnodeTaskItemSubmenu",
        "BaseComponent",    
        "SeparatorItem",
        "ToggleItem",
        "ExecItem",
        "AltExecItem",
        "StringItem",
        "StringListItem",
        "DecimalItem",
        "TaskHistoryItem",
        "TaskItem",
        "UserItem",
        "TimerItem",
        "CheckpointItem",
        "FloatItem"
    };

    const DMENU_Type_t types[DMENU_ComponentTypeCount] =
    {
        ndgame.Types.DMENU_Types_MenuGroup,
        ndgame.Types.DMENU_Types_Menu,
        ndgame.Types.DMENU_Types_DynMenu,
        ndgame.Types.DMENU_Types_WeaponUpgradesMenu,
        ndgame.Types.DMENU_Types_ItemSubmenu,
        ndgame.Types.DMENU_Types_TaskItemSubmenu,
        ndgame.Types.DMENU_Types_SubnodeTaskItemSubmenu,
        ndgame.Types.DMENU_Types_BaseComponent,
        ndgame.Types.DMENU_Types_SeparatorItem,
        ndgame.Types.DMENU_Types_ToggleItem,
        ndgame.Types.DMENU_Types_ExecItem,
        ndgame.Types.DMENU_Types_AltExecItem,
        ndgame.Types.DMENU_Types_StringItem,
        ndgame.Types.DMENU_Types_StringListItem,
        ndgame.Types.DMENU_Types_DecimalItem,
        ndgame.Types.DMENU_Types_TaskHistoryItem,
        ndgame.Types.DMENU_Types_TaskItem,
        ndgame.Types.DMENU_Types_UserItem,
        ndgame.Types.DMENU_Types_TimerItem,
        ndgame.Types.DMENU_Types_CheckpointItem,
        ndgame.Types.DMENU_Types_FloatItem
    };
    
    for(int i = 0; i < DMENU_ComponentTypeCount; i++)
    {
        if (type != types[i])
        {
            continue;
        }
        
        if(!names[i])
        {
            strncpy(return_string, "(null)", sizeof(return_string));
            break;
        }
        strncpy(return_string, names[i], sizeof(return_string));
        break;
    }

    return return_string;
}







// Recursively check every item and submenu for an item matching the specified dmenu simple type and component name
static void * DMENU_FindComponent(const char * expected_component_name, dmenu_menu_t * start_menu, DMENU_sType_t expected_component_stype, char recurse)
{
    int ret;
    dmenu_menu_t * menu;
    DMENU_MenuGroupIndex_t curr_base_index = 0;
#if VERBOSITY > 1
    echo("Beginning search for %s", expected_component_name);
#endif

    if (start_menu == nullptr)
    {
    #if VERBOSITY > 1
        echo("No start menu provided.");
    #endif
        dmenu_menu_group_t * parent_group;
        
    _recheck:
        parent_group = *(&ndgame.DevMenu + curr_base_index);
        __rerrv(parent_group == null, nullptr, "Null parent base in ndgame struct at ndgame.DevMenu + %d. Aborting", curr_base_index)


        menu = (dmenu_menu_t *) read_ulong((unsigned long *) &parent_group->root_menu);
        __rerrv(menu == (dmenu_menu_t *) -1, nullptr, "read_ulong returned error when reading root menu from menu group #%d", curr_base_index)
        __rerrv(menu == (dmenu_menu_t *) nullptr, nullptr, "DMENU::MenuGroup has no root DMENU::Menu. Aborting")
    }
    else{
    #if VERBOSITY > 1
        echo("Start menu provided. (0x%llX)", start_menu);
    #endif
        menu = start_menu;
    }
    

    

    

    void * pItem = (void *) read_ulong((unsigned long *) &menu->FirstItem);
    char parent_name[0xFF];

#if DEBUG
    // Read current menu name before checking for an empty menu
    ret = read_string((const char *) read_ulong((unsigned long *) &menu->pMenuName), parent_name);
    __err(ret == -1, "WARNING: Failed reading name of root menu from menu group \"%s\", it's probably gonna shit the bed after this.", expected_component_name)
#else
    strncpy(parent_name, "Menu", sizeof(parent_name));
#endif

    if (pItem == nullptr)
    {
#if VERBOSITY > 1
        echo("%s contains no items, aborting", parent_name);
#endif
        return nullptr;
    }

#if VERBOSITY > 2
    echo("Searching %s for %s", parent_name, expected_component_name);
#endif

    
    int depth = 0;
    void * history[0x20]; // surely there's no place with a submenu depth even approaching 32, so this should be more than sufficient in size

    char next_is_menu;

    DMENU_sType_t base_type;
    char entry_name[0xFF];
    const char * entry_name_ptr;
    
    next_is_menu = 0;
    while(pItem != nullptr)
    {
        // Get base type of item
        base_type = DMENU_GetBaseType(pItem);
        
        // Read component name
        entry_name_ptr = (const char *) read_ulong((unsigned long *) &((dmenu_item_t *) pItem)->pItemText);
        if (entry_name_ptr == (const char *) nullptr)
        {
            goto _no_name;
        }

        ret = read_string(entry_name_ptr, entry_name);
        __rerrv(ret == -1, nullptr, "Failed reading name from component at 0x%llX when searching for component \"%s\" Aborting.", pItem, expected_component_name)

        

        // Check for matching base type and component name
        if (expected_component_stype == base_type && !strncmp(expected_component_name, entry_name, strlen(entry_name)))
        {
#if   VERBOSITY > 2
            kprintf("Found specified item at 0x%llX\n", pItem);
#elif VERBOSITY > 1
            kprintf("\n");
#endif
            return pItem;
        }

        
        _no_name:
        // Menu
        if (next_is_menu)
        {
            // Read next item pointer
            pItem = (void *) read_ulong((unsigned long *) &((dmenu_menu_t *) pItem)->FirstItem);
            next_is_menu = 0;
        }
        // Item
        else {
            if (base_type == DMENU_sType_ItemSubmenu && recurse > 0)
            {
                // Item Submenu
                pItem = (void *) read_ulong((unsigned long *) &((dmenu_item_t *) pItem)->ReturnBuffer);

                history[++depth] = (void *) read_ulong((unsigned long *) &((dmenu_item_t *) pItem)->NextItem);

                next_is_menu = 1;
            }
            else{
                pItem = (void *) read_ulong((unsigned long *) &((dmenu_item_t *) pItem)->NextItem);
                next_is_menu = 0;
            }
        }
        
        if (recurse < 1)
        {
            continue;
        }


        while (pItem == nullptr && depth >= 0)
        {
            pItem = history[depth];
            history[depth--] = nullptr;
        
            next_is_menu = 0;
        }
    }
#if VERBOSITY > 1
    kprintf("\n");
#endif


    if (curr_base_index < 2)
    {
#if VERBOSITY > 2
        echo("Didn't find component %s in menu #%d; checking next one", expected_component_name, curr_base_index);
#endif
        curr_base_index++;
        goto _recheck;
    }
    
    return nullptr;

}








// Get the address of the first item in the desired parent menu for which the entry name (from the item_text ptr) matches the provided item_name 
// Parent indexes:
// <=0 == Dev Menu
// 1 == Quick Menu
// >=2 == Favorites Menu
dmenu_item_t * DMENU_FindItem(const char * item_name, dmenu_menu_t * start_menu, char recurse)
{
    return DMENU_FindComponent(item_name, start_menu, DMENU_sType_Item, recurse);
}




// Get the address of the first menu in the desired parent menu for which the entry name (from the item_text ptr) matches the provided menu_name 
// Parent indexes:
// <=0 == Dev Menu
// 1 == Quick Menu
// >=2 == Favorites Menu
dmenu_menu_t * DMENU_FindMenu(const char * menu_name, dmenu_menu_t * start_menu, char recurse)
{
    return DMENU_FindComponent(menu_name, start_menu, DMENU_sType_Item, recurse);
}




// Get the address of the first submenu item in the desired parent menu for which the entry name (from the item_text ptr) matches the provided submenu_name
// Parent indexes:
// <=0 == Dev Menu
// 1 == Quick Menu
// >=2 == Favorites Menu
dmenu_item_t * DMENU_FindSubmenu(const char * submenu_name, dmenu_menu_t * start_menu, char recurse)
{
    return DMENU_FindComponent(submenu_name, start_menu, DMENU_sType_Item, recurse);
}




// Get the root menu of the specified menu group without loading the base in to memory first
dmenu_menu_t * DMENU_GetRootMenu(DMENU_MenuGroupIndex_t menu_group_index)
{
    // Why did I write it this way?!
    return ((dmenu_menu_t *) read_ulong((unsigned long *) &(* (dmenu_menu_group_t **) ((unsigned long) &ndgame.DevMenu + menu_group_index * sizeof(dmenu_menu_group_t *)))->root_menu));
}








// Copy the dmenu_menu_group_t pointed to by the dmenu_menu_group_t * at the provided address in the traced process' memory into the provided menu group struct
int DMENU_LoadMenuGroup(const dmenu_menu_group_t * address, dmenu_menu_group_t * menu_group)
{
    return read_bytes(sizeof(dmenu_menu_group_t), (byte *) address, (byte *) menu_group) != sizeof(dmenu_menu_group_t);
}




// Copy the dmenu_menu_t at the provided address in the traced process' memory into the provided menu struct
int DMENU_LoadMenu(const dmenu_menu_t * address, dmenu_menu_t * menu)
{
    return read_bytes(sizeof(dmenu_menu_t), (byte *) address, (byte *) menu) != sizeof(dmenu_menu_t);
}




// Copy the dmenu_item_t at the provided address in the traced process' memory into the provided item struct
int DMENU_LoadItem(const dmenu_item_t * address, dmenu_item_t * item)
{
    return read_bytes(sizeof(dmenu_item_t), (byte *) address, (byte *) item) != sizeof(dmenu_item_t);
}





void * DMENU_CreateBoolEventHandler(void * event){
    return nullptr;
}


void * DMENU_CreateFuncEventHandler(void * event) {
    size_t amount = 20;
    const long returns = -4395318880458714881L;
    byte handler_buffer[0x20] = {0};
    handler_buffer[4] = 0x0C; // Amount of bytes to jump when not calling the handler function
    handler_buffer[5] = 0x48;
    

    if (*((int*) event) != 0) {
        amount += 10;
        handler_buffer[4] = 0x10;
        handler_buffer[6] = 0xB8;
        *((long *) &handler_buffer[7]) = (long) * (long *) event;
        *((long *) &handler_buffer[12]) = returns;
    }
    else {
        handler_buffer[6] = 0xC7;
        handler_buffer[7] = 0xC0;
        *((int *) &handler_buffer[8]) = (int) *((int *) event + 1);
        *((long *) &handler_buffer[16]) = returns;
    }


    void * ret = proc_malloc(0x20);
    __rerrv(ret == (void *) -1, (void *) -1, "Proc malloc failed when allocating space for event handler, unable to create event handler for 0x%llX", event)

    __rerrv(write_bytes(amount, (byte *) ret, (byte *) handler_buffer) == -1, (void *) -1, "Failed writing created event handler to allocated memory at 0x%llX in tracee", ret)

    return ret;
}















//#
//## DMENU Component Creation Functions
//#
#pragma region

// Initialize the provided dmenu_component_t (pComponent), setting basic dmenu_component_t structure properties
static int CreateBaseComponent(dmenu_item_t * pComponent, const char * component_name)
{
    int ret = 0;
    char * str_dest;
    int name_length;
    
    // Zero item in tracee's memory
    for (unsigned i = 0; i < sizeof(dmenu_item_t); i++)
    {
        ret += write_byte((byte *) pComponent + i, (byte) 0);

        __errg(ret != 0, __break, "Failed writing zero byte to struct in tracee's memory. (wrote %d out of %d bytes)", i, sizeof(dmenu_item_t))
    }

__break:
    ret += write_ulong((unsigned long *) &pComponent->vPtr, (unsigned long) ndgame.Types.DMENU_Types_BaseComponent);
    
    ret += write_uint(&pComponent->OffStateColour, (unsigned) 0xFFC8C8C8); // White
    ret += write_uint(&pComponent->OnStateColour,  (unsigned) 0xFF00FFFF); // Yellow
    
    ret += write_uint(&pComponent->UnknownInt, (unsigned) 0xFFB0FFB0); // Value it always has, still not sure what this does. My original assumption appears to be wrong, though
    
    
    ret += write_uint((unsigned *) &pComponent->_ItemCount, 1);
    ret += write_uint((unsigned *) &pComponent->_SelectionIndex, 1);



    // Write component name
    if (component_name == NULL)
    {
        component_name = "unnamed";
        echo("Unnamed item created");
    }
    else {
        name_length = strlen(component_name);
        if (name_length < 0x20)
        {
            str_dest = (char *) &pComponent->ItemText;
            write_string(str_dest, component_name);
        }
        else {
            echo("Item name \"%s\" does not fit the default component name/text buffer, allocating extended buffer", component_name);
            if (name_length < 0xFF)
            {
                name_length = 0xFF;
            }

            str_dest = (char *) proc_malloc(name_length + 1);
            __rerrv(str_dest == NULL, 1, "Unable to allocate space for large component name!!!")
            
            write_string(str_dest, component_name);
            str_dest[name_length] = 0;
        }

        ret += write_ulong((unsigned long *) &pComponent->pItemText, (unsigned long) str_dest);

#if VERBOSITY > 1
        echo("%s created", component_name);
#endif
    }



    // Check for and report the number of failed processes
    __err(ret != 0, "%d write processes failed when creating base component \"%s\" (0x%llX).", ret, component_name, pComponent)

    return ret != 0;
}





// Initialize the provided dmenu_menu_t (pMenu), setting basic dmenu_component_t structure properties and additional menu-related ones
static int CreateMenuComponent(dmenu_menu_t * pMenu, const char * MenuName, dmenu_menu_t * pParent, void * Callback, void * MenuVariable)
{
    // Create component base
    int ret = CreateBaseComponent((dmenu_item_t *) pMenu, MenuName);
    __rerrv(ret != 0, 1, "Failed creating base component for menu %s, aborting.", MenuName)


#if VERBOSITY > 1    
    echo("Base component created, finishing menu creation");
#endif
    // Item Class/Type (vTable pointer)
    ret += write_ulong((unsigned long *) &pMenu->vPtr, (unsigned long) ndgame.Types.DMENU_Types_Menu);

    // Callback
    ret += write_ulong((unsigned long *) &pMenu->Callback, (unsigned long) Callback);

    // Menu Variable
    ret += write_ulong((unsigned long *) &pMenu->MenuVariable, (unsigned long) MenuVariable);

    // Menu Variable
    ret += write_ulong((unsigned long *) &pMenu->Parent, (unsigned long) pParent);

    
    // Check for and report the number of failed processes
    __err(ret != 0, "%d write processes failed when creating %s \"%s\".", ret, DMENU_GetTypeAsString(ndgame.Types.DMENU_Types_Menu), MenuName);

    return ret;
}





// Initialize the provided dmenu_item_t (pComponent), setting basic dmenu_component_t structure properties and additional itemSubmenu-related ones
static int CreateItemSubmenuComponent(dmenu_item_t * pComponent, const char * ItemSubmenu, dmenu_menu_t * pChild, void * ItemEventHandler, void * ItemVariable)
{
    // Create component base
    int ret = CreateBaseComponent(pComponent, ItemSubmenu);
    __rerrv(ret != 0, 1, "Failed creating base component for submenu %s, aborting.", ItemSubmenu)
    

#if VERBOSITY > 1    
    echo("Base component created, finishing item submenu creation");
#endif
    // Item Class/Type (vTable pointer)
    ret |= write_ulong((unsigned long *) &pComponent->vPtr, (unsigned long) ndgame.Types.DMENU_Types_ItemSubmenu);


    // Event Handler type
    ret |= write_uint((unsigned *) &pComponent->EventEventHandlerTypeID, (unsigned) DMENU_EventHandlerType_ItemSubmenu);
    
    // Event Handler
    ret |= write_ulong((unsigned long *) &pComponent->EventHandler, (unsigned long) ItemEventHandler);


    // Item Variable
    ret |= write_ulong((unsigned long *) &pComponent->ItemVariable, (unsigned long) ItemVariable);

    // Item return buffer
    ret |= write_ulong((unsigned long *) &pComponent->ReturnBuffer, (unsigned long) pChild);
    
    
    // Check for and report the number of failed processes
    __err(ret != 0, "%d write processes failed when creating %s \"%s\".", DMENU_GetTypeAsString(ndgame.Types.DMENU_Types_ItemSubmenu), ItemSubmenu)

    return ret;
}





// Initialize the provided dmenu_item_t (pComponent), setting basic dmenu_component_t structure properties and important item info
// (Type, event handler)
static int CreateGeneralComponent(dmenu_item_t * pComponent, const char * ItemName, void * ItemVariable, DMENU_Type_t ItemType, DMENU_item_eh_type_t EventEventHandlerType, void * EventHandler)
{
    // Create component base
    int ret = CreateBaseComponent(pComponent, ItemName);
    __rerrv(ret != 0, 1, "Failed creating base component for %s, aborting.", ItemName)


    #if VERBOSITY > 1
    echo("Base component created, finishing general component");
    #endif
    
    // Finish general component initialization

    // Item Class/Type (vTable pointer)
    ret += write_ulong((unsigned long *) &pComponent->vPtr, (unsigned long) ItemType);
    // Event Handler type
    ret += write_uint((unsigned *) &pComponent->EventEventHandlerTypeID, (unsigned) EventEventHandlerType);
    // Event Handler
    ret += write_ulong((unsigned long *) &pComponent->EventHandler, (unsigned long) EventHandler);
    // Item Variable
    ret += write_ulong((unsigned long *) &pComponent->ItemVariable, (unsigned long) ItemVariable);
    // Item return buffer
    ret += write_ulong((unsigned long *) &pComponent->ReturnBuffer, (unsigned long) ItemVariable);
    
    
    // Check for and report the number of failed processes
    __err(ret != 0, "%d write processes failed when creating %s \"%s\".", DMENU_GetTypeAsString(ItemType), ItemName)

    return ret;
}








// Initialize a provided DMENU::Menu (pMenu) with the specified name, parent, plus an optional callback and/or menu variable
int DMENU_CreateMenu(dmenu_menu_t * pMenu, const char * MenuName, dmenu_menu_t * pParent, void * Callback, void * MenuVariable)
{
    return CreateMenuComponent(pMenu, MenuName, pParent, Callback, MenuVariable);
}



// Initialize a provided DMENU::ItemSubmenu (pItemSubmenu) with the specified name, and an optional event handler and/or submenu variable
int DMENU_CreateItemSubmenu(dmenu_item_t * pItemSubmenu, const char * SubmenuName, dmenu_menu_t * pNewSubmenu, void * CustomEventHandler, void * SubmenuVariable)
{
    return CreateItemSubmenuComponent(pItemSubmenu, SubmenuName, (void *) pNewSubmenu, CustomEventHandler, SubmenuVariable) != 0;
}



// Initialize a provided DMENU::Item (pItem) of type ToggleItem with the specified name, variable, and an optional alternate event handler
int DMENU_CreateToggleItem(dmenu_item_t * pItem, const char * ItemName, void * ItemVariable, void * EventHandler)
{
    if (EventHandler == nullptr)
    {
        EventHandler = ndgame.EventHandlers.DMENU_Handlers_ToggleItem;
    }

    return CreateGeneralComponent(pItem, ItemName, ItemVariable, ndgame.Types.DMENU_Types_ToggleItem, DMENU_EventHandlerType_ToggleItem, EventHandler) != 0;
}



// Initialize a provided DMENU::Item (pItem) of type ExecItem with the specified name, variable, and an optional event handler
int DMENU_CreateExecItem(dmenu_item_t * pItem, const char * ItemName, void * ItemFunction)
{
    int ret = CreateGeneralComponent(pItem, ItemName, nullptr, ndgame.Types.DMENU_Types_ExecItem, DMENU_EventHandlerType_ExecItem, ItemFunction) != 0;
    
    if (ret == 0)
    {
        ret = write_ulong((unsigned long *) &pItem->_SelectionIndex, (unsigned long) 0);
        ret = write_ulong((unsigned long *) &pItem->_ItemCount, (unsigned long) 0);
    }
    return ret;
}








// Shorthand for allocating the memory for, creating a new dmenu_menu_t
// If the menu has not yet been created, sets *ppMenu to the newly-allocated pMenu. If the menu already exists as a submenu for pParent, sets *ppMenu to the existing menu
//
// Returns:
// If a new menu is created, returns 1
// If the menu is found to already exist in pParent's children, 2 is returned
// On failure, returns -1
int DMENU_FullCreateMenu(dmenu_menu_t * pParent, dmenu_menu_t ** ppMenu, const char * MenuName, void * Callback, void * MenuVariable)
{
    dmenu_menu_t * menuChk = DMENU_FindMenu(MenuName, pParent, false);
    __rerrv(menuChk == (dmenu_menu_t *) -1, -1, "An error occured when searching the child menus of the provided menu at 0x%llX's for %s", pParent, MenuName);

    if (menuChk > (long) 0)
    {
        *ppMenu = menuChk;
        echo("Menu \"%s\" already added to specified menu group", MenuName);
        return 2;
    }



    // Allocate space for new menu
    dmenu_menu_t * pMenu = (dmenu_menu_t *) proc_malloc(align(sizeof(dmenu_menu_t)));
    __rerrv(!pMenu, -1, "Error allocating space for item");


    // Initialize the DMENU::Menu
    int ret = DMENU_CreateMenu(pMenu, MenuName, pParent, Callback, MenuVariable);
    __rerrv(ret != 0, -1, "Failed to create item. Aborting to avoid breaking pParent")
    
    *ppMenu = pMenu;
    return 1;
}




// Shorthand for allocating the memory for, creating a new dmenu_item_t ItemSubmenu
// If the submenu has not yet been created, sets *ppItem to the newly-allocated pItem. If the submenu already exists in pParent, sets *ppItem to the existing submenu
//
// Returns:
// If a new submenu is created, returns 1
// If the submenu is found to already exist in pParent, 2 is returned
// On failure, returns -1
int DMENU_FullCreateItemSubmenu(dmenu_menu_t * pParent, dmenu_item_t ** ppItem, const char * ItemSubmenuName, dmenu_menu_t * pNewSubmenu, void * CustomEventHandler, void * SubmenuVariable)
{
    dmenu_item_t * itemChk;
    if (ItemSubmenuName == nullptr)
    {
        ItemSubmenuName = "<unnamed>";
    }
    else {
        itemChk = DMENU_FindItem(ItemSubmenuName, pParent, false);
        __rerrv(itemChk == (dmenu_item_t *) -1, -1, "An error occured when searching the provided item in the menu at 0x%llX for %s", pParent, ItemSubmenuName)
    
        if (itemChk > (long) 0) {
            echo("Item Submenu \"%s\" already added to specified menu group", ItemSubmenuName);
            *ppItem = itemChk;
            return 2;
        }
    }



    // Allocate space for new menu entry
    dmenu_item_t * pItem = (dmenu_item_t *) proc_malloc(align(sizeof(dmenu_item_t)));
    __rerrv(!pItem, -1, "Error allocating space for %s", ItemSubmenuName);


    // Initialize the DMENU::ItemSubmenu
    int ret = DMENU_CreateItemSubmenu(pItem, ItemSubmenuName, pNewSubmenu, CustomEventHandler, SubmenuVariable);
    __rerrv(ret != 0, -1, "Failed to create item submenu. Aborting to avoid breaking pParent")
    *ppItem = pItem;

    
    // Append the newly-created DMENU::ItemSubmenu to the provided DMENU::Menu (pParent)
    ret = AppendItemToParent(pParent, pItem);
    __rerrv(ret != 0, -1, "Failed to append the created toggle item at 0x%llX to the parent menu at 0x%llX", pItem, pParent);
    
    return 1;
}




// Shorthand for allocating the memory for, creating a new dmenu_item_t ToggleItem
// If the item has not yet been created, sets *ppItem to the newly-allocated pItem. If the item already exists in pParent, sets *ppItem to the existing item
//
// Returns:
// If a new item is created, returns 1
// If the item is found to already exist in pParent, 2 is returned
// On failure, returns -1
int DMENU_FullCreateToggleItem(dmenu_menu_t * pParent, dmenu_item_t ** ppItem, const char * ItemName, void * ItemVariable, void * CustomEventHandler)
{
    dmenu_item_t * itemChk;
    if (ItemName == nullptr)
    {
        ItemName = "<unnamed>";
    }
    else {
        itemChk = DMENU_FindItem(ItemName, pParent, false);
        __rerrv(itemChk == (dmenu_item_t *) -1, -1, "An error occured when searching the provided item in the menu at 0x%llX for %s", pParent, ItemName)

        if (itemChk > (long) 0) {
            echo("Item \"%s\" already added to specified menu group", ItemName);
            *ppItem = itemChk;
            return 2;
        }
    }



    // Allocate space for new menu entry
    dmenu_item_t * pItem = (dmenu_item_t *) proc_malloc(align(sizeof(dmenu_item_t)));
    __rerrv(!pItem, -1, "Error allocating space for %s", ItemName)
    
    
    // Initialize the DMENU::Item
    int ret = DMENU_CreateToggleItem(pItem, ItemName, ItemVariable, CustomEventHandler);
    __rerrv(ret != 0, -1, "Failed to create item. Aborting to avoid breaking pParent")
    
    
    *ppItem = pItem;
    // Append the newly-created DMENU::ItemSubmenu to the provided DMENU::Menu (pParent)
    ret = AppendItemToParent(pParent, pItem);
    __rerrv(ret != 0, -1, "Failed to append the created toggle item at 0x%llX to the parent menu at 0x%llX", pItem, pParent);

    return 1;
}




// Shorthand for allocating the memory for, creating a new dmenu_item_t ToggleItem
// If the item has not yet been created, sets *ppItem to the newly-allocated pItem. If the item already exists in pParent, sets *ppItem to the existing item
//
// Returns:
// If a new item is created, returns 1
// If the item is found to already exist in pParent, 2 is returned
// On failure, returns -1
int DMENU_FullCreateExecItem(dmenu_menu_t * pParent, dmenu_item_t ** ppItem, const char * ItemName, void * ItemFunction)
{
    dmenu_item_t * itemChk;
    if (ItemName == nullptr)
    {
        ItemName = "<unnamed>";
    }
    else {
        itemChk = DMENU_FindItem(ItemName, pParent, false);
        __rerrv(itemChk == (dmenu_item_t *) -1, -1, "An error occured when searching the provided item in the menu at 0x%llX for %s", pParent, ItemName)

        if (itemChk > (long) 0) {
            echo("Item \"%s\" already added to specified menu group", ItemName);
            *ppItem = itemChk;
            return 2;
        }
    }



    // Allocate space for new menu entry
    dmenu_item_t * pItem = (dmenu_item_t *) proc_malloc(align(sizeof(dmenu_item_t)));
    __rerrv(!pItem, -1, "Error allocating space for %s", ItemName)
    
    
    // Initialize the DMENU::ItemSubmenu
    int ret = DMENU_CreateExecItem(pItem, ItemName, ItemFunction);
    __rerrv(ret != 0, -1, "Failed to create item. Aborting to avoid breaking pParent")
    *ppItem = pItem;
    
    
    // Append the newly-created DMENU::ItemSubmenu to the provided DMENU::Menu (pParent)
    ret = AppendItemToParent(pParent, pItem);
    __rerrv(ret != 0, -1, "Failed to append the created toggle item at 0x%llX to the parent menu at 0x%llX", pItem, pParent);

    return 1;
}
#pragma endregion
















//#
//## Region for dmenu manipulation funcs like appending items or clearing menus //! write me a new region name
//#
#pragma region

//! write me
int AppendItemToParent(dmenu_menu_t * parent_menu, dmenu_item_t * item)
{
    dmenu_item_t
        **next_item_p = &parent_menu->FirstItem,
        *current_item = NULL,
        *prev_item
    ;


    // get the last item in the menu, if it has any contents
    do {
        prev_item = current_item;
        current_item = (dmenu_item_t *) read_ulong((unsigned long *) next_item_p);
        __rerrv((current_item == (dmenu_item_t *) -1 && errno != 0), 1, "ERROR: Failed reading next item when trying to find last item in menu");

        next_item_p = &current_item->NextItem;
        
    } while (current_item != NULL && errno == 0);
    
    if (prev_item == NULL)
    {
        // Default to the menu's first item if it has no entries
        next_item_p = &parent_menu->FirstItem;
    }
    else{
        next_item_p = &prev_item->NextItem;
    }


    
    int ret;
    ret = write_ulong((unsigned long *) next_item_p, (unsigned long) item);
    __rerrv(ret != 0, 1, "ERROR: unable to write item pointer to game memory, aborting append function. ");

    // Assign parent menu and set next item
    write_ulong((unsigned long *) &item->NextItem, 0);
    write_ulong((unsigned long *) &item->Parent, (u_long) parent_menu);

    // Increment parent menu's item count, and set that unknown bool to 1 like the game does (menu updated, maybe? still need to figure out what this boolean is)
    write_uint((unsigned int *) &parent_menu->ItemCount, read_uint(&parent_menu->ItemCount) + 1);
    write_uint((unsigned int *) &parent_menu->UnknownBool, 1);
    



    if (0)
    // if (read_byte((byte *) &parent_menu->_UnknownMenuBool))
    {
        echo("updating menu");
        
        void * update_menu;
        update_menu = (void *) read_ulong((unsigned long *) read_ulong((unsigned long *) &item->vPtr) + 0x18);
        if (!update_menu)
        {
            echo("Unable to read item's vPtr!!");
            return 1;
        }


        struct reg args;
        // ret = proc_set_args(&args, (uintptr_t) item, 0, 0, 0, 0, 0, 0);
        ret = proc_set_args(&args, (uintptr_t) parent_menu, 0, 0, 0, 0, 0, 0);
        __rerrv(ret != 0, 1, "ERROR: Unable to set args for call to menu update function.")
        
        
        ret = proc_call(update_menu, nullptr, &args);
        __rerrv(ret != 0, 1, "ERROR: Failed calling menu update function.")
    }

    return 0;
}




//! write me //! test me
int PrependItemToParent(dmenu_menu_t * parent_menu, dmenu_item_t * item)
{
    int ret;
    dmenu_item_t * first_item;

    first_item = (dmenu_item_t *) read_ulong((unsigned long *) &parent_menu->FirstItem);
    __rerrv((first_item == (dmenu_item_t *) -1 && errno != 0), 1, "PrependItemToPArent Failed first read", 1)

    // Assign parent menu and set next item
    if (first_item != NULL)
    {
        write_ulong((unsigned long *) &item->NextItem, (unsigned long) first_item);
    }
    write_ulong((unsigned long *) &parent_menu->FirstItem, (unsigned long) item);
    write_ulong((unsigned long *) &item->Parent, (unsigned long) parent_menu);

    // Increment parent menu's item count, and set that unknown bool to 1 like the game does (menu updated, maybe? still need to figure out what this boolean is)
    write_uint((unsigned int *) &parent_menu->ItemCount, read_uint(&parent_menu->ItemCount) + 1);
    write_uint((unsigned int *) &parent_menu->UnknownBool, 1);
    



    char _menu_is_open;
    _menu_is_open = (char) read_byte((byte *) &parent_menu->_UnknownMenuBool);

    if (_menu_is_open)
    {
        echo("updating menu");
        
        void * update_menu;
        update_menu = (void *) read_ulong((unsigned long *) read_ulong((unsigned long *) &item->vPtr) + 0x18);
        if (!update_menu)
        {
            echo("Unable to read item's vPtr!!");
            return 1;
        }
        

        struct reg args;
        ret = proc_set_args(&args, (uintptr_t) item, 0, 0, 0, 0, 0, 0);
        __rerrv(ret != 0, 1, "ERROR: Unable to set args for call to menu update function.")
        
        
        ret = proc_call(update_menu, nullptr, &args);
        __rerrv(ret != 0, 1, "ERROR: Failed calling menu update function.")
    }

    return 0;
}




//! write me //! test me
int InsertItemInParent(dmenu_menu_t * parent_menu, dmenu_item_t * item, const char * target_item_name, char prepend)
{
    return 1;

    dmenu_item_t * target_item;
    dmenu_menu_t * menu_buf;
    dmenu_menu_group_t * base;

    menu_buf = parent_menu;
    do {
        base = (dmenu_menu_group_t *) read_ulong((unsigned long *) &menu_buf->MenuGroup);

        if (base != (dmenu_menu_group_t *) nullptr)
        {
            break;
        }

        menu_buf = (dmenu_menu_t *) read_ulong((unsigned long *) &menu_buf->Parent);
        __rerrv(menu_buf == (dmenu_menu_t *) nullptr, 1, "Failed to find menu group for parent menu when inserting item. (all parent menus have null bases, and we've run out of parents!!)");

    } while (1);





    target_item = (dmenu_item_t *) DMENU_FindComponent(target_item_name, parent_menu, DMENU_sType_Item, false);
    if (target_item == nullptr)
    {
        if (errno)
        {
            echo("ERROR: failed finding dmenu component \"%s\". (error: %s)", target_item_name, strerror(errno));
            return 1;
        }
    }

    //! TODO: Write this function
    if (prepend)
    {
        // Read the parent menu of the found item, and get the preceeding item to the target.

        return 0;
    }


    
    return 0;
}
#pragma endregion










//#
//## Miscellaneous DMENU reverse-engineering functions/structs/enums
//#
#pragma region
// Enum for specifying the struct to be used in the dmenu reversing scanner
typedef enum DMENU_ReversingScanner_Type : char {
    stMenu,
    stItem
} DMENU_ReScanner_Type_t;

// DMENU_RunReversingChecks-specific struct
typedef struct DMENU_ReversingScanner_Check {
    DMENU_ReScanner_Type_t Type;
    unsigned long Offset;
    const char * Name;
    unsigned long Buffer;
} DMENU_ReScanner_Check_t;
// do_DumpMiscComponentInfo-specific struct
typedef struct DMENU_ReversingScanner {
    char Name[0xFF];       // Component name
    char ParentName[0xFF]; // Component's parent name
    DMENU_Type_t Type;     // Component "type" (class vPtr)
    char dType[0x40];      // Component Type as String 
    dmenu_item_t * pItem;  // Pointer to item itself in the tracee's memory
    unsigned long ReturnBuffer; // Item event handler return value storage //!
    unsigned long ItemVariable; // Item tag
    unsigned long EventHandler; // Event Handler/Callback


    // Detailed-Scanner reserved
    size_t CheckCount;
    DMENU_ReScanner_Check_t * Checks;
    
} DMENU_ReScanner_t;

static void RunScannerCheck(DMENU_ReScanner_Type_t scannerType, DMENU_ReScanner_t Scanner[], unsigned * ScannerCount, void * pComponent, void * pItem, DMENU_Type_t type, const char * dtype)
{
    unsigned long chk;
    if (Scanner[*ScannerCount].CheckCount > 0)
    {
        for (unsigned i = 0; i < Scanner[*ScannerCount].CheckCount; i++)
        {          
            if (Scanner[*ScannerCount].Checks[i].Type != scannerType)
            {
                continue;
            }


            //! TODO: Add support for specific datatype sizes
            chk = *(unsigned long *) (((char *) pComponent) + Scanner[*ScannerCount].Checks[i].Offset);
            
            if (chk != 0)
            {
                // echo("\n# Check value non-null for item at 0x%llX\n# Check Offset: 0x%llX\n# Check Value: 0x%llX\n", pItem, Scanner[*ScannerCount].CheckOffsets[i], chk);
                Scanner[*ScannerCount].Checks[i].Buffer = chk;

                Scanner[*ScannerCount].pItem = pItem;
                Scanner[*ScannerCount].Type = type;
                strncpy(Scanner[*ScannerCount].dType, dtype, sizeof(Scanner[*ScannerCount].dType));

                //! TODO: Replace these dmenu_item_t casts with dmenu_component_t ones
                Scanner[*ScannerCount].ItemVariable = ((dmenu_item_t *) pComponent)->ItemVariable;

                if (scannerType == stMenu)
                {
                    Scanner[*ScannerCount].EventHandler = (unsigned long) ((dmenu_menu_t *) pComponent)->Callback;
                    Scanner[*ScannerCount].ReturnBuffer = 0xDEADBEEF;
                }
                else{
                    Scanner[*ScannerCount].ReturnBuffer = ((dmenu_item_t *) pComponent)->ReturnBuffer;
                    Scanner[*ScannerCount].EventHandler = (unsigned long) ((dmenu_item_t *) pComponent)->EventHandler;
                }

                read_string((void *) read_ulong((unsigned long *) &((dmenu_item_t *) pComponent)->Parent->pMenuName), Scanner[*ScannerCount].ParentName);
                
                if (((dmenu_item_t *) pComponent)->pItemText)
                {
                    read_string(((dmenu_item_t *) pComponent)->pItemText, Scanner[*ScannerCount].Name);
                }
                else {
                    strcpy(Scanner[*ScannerCount].Name, "--------------------------------");
                }

                ++*ScannerCount;
            }
        }
    }
}

// DMENU_RunReversingChecks-specific function
static void PrintReScannerContents(DMENU_ReScanner_t Scanner[], size_t ScannerCount, const char * MenuGroupName, char ShowNullChecks)
{
    if (MenuGroupName == nullptr)
    {
        MenuGroupName = "<unnamed>";
    }

    const char * menuString = "Menu";
    const char * itemString = "Item";
    const char * currentTypeString = nullptr;

    kprintf("\n");
    for (unsigned i = 0; i < ScannerCount; i++)
    {
        kprintf(
            "# /%s/%s/%s\n# {\n#     0x%llX\n#     Type: 0x%llX (%s)\n#     Item Variable: 0x%llX\n#     Return Buffer: 0x%llX\n# }\n",

            MenuGroupName, Scanner[i].ParentName, Scanner[i].Name, (unsigned long long) Scanner[i].pItem, (unsigned long long) Scanner[i].Type, Scanner[i].dType, Scanner[i].ItemVariable, Scanner[i].ReturnBuffer
        );

        if (Scanner[i].CheckCount > 0)
        {
            char scannerOut[0x1FC] = {"# DR Scanner:\n"};

            for (unsigned j = 0; j < Scanner[i].CheckCount; j++)
            {
                if (Scanner[i].Checks[j].Buffer != 0 && !ShowNullChecks)
                {
                    if (Scanner[i].Checks[j].Type == stItem)
                    {
                        currentTypeString = itemString;
                    }
                    else{
                        currentTypeString = menuString;
                    }

                    snprintf(&scannerOut[strnlen(scannerOut, sizeof(scannerOut) - 1)], sizeof(scannerOut), "# DMENU::%s.%s: 0x%llX = 0x%llX\n", currentTypeString, Scanner[i].Checks[j].Name, (unsigned long long) Scanner[i].Checks[j].Offset, (unsigned long long) Scanner[i].Checks[j].Buffer);
                }
            }
            kprintf("%s\n", (char *) scannerOut);
        }
        else{
            kprintf("\n");
        }
    }
}

// Check every dmenu entry in the dev & quick menus for ones with at least one of the specified checks being non-null
//! TODO: Finish refining this. it treats everything as a 64-bit unsigned integer
void DMENU_RunReversingChecks()
{
    //#
    //## Basic null checks
    //#
    __rerr(ndgame.DevMenu == 0, "Dev Menu group pointer was null")

    //# Load menu group
    dmenu_menu_group_t menuGroup;
    DMENU_LoadMenuGroup(ndgame.DevMenu, &menuGroup);
    __rerr(menuGroup.root_menu == 0, "Provided menu group at 0x%llX has no menus.", ndgame.DevMenu)

    //# In case we haven't finished reversing the current game enough to have DMENU component subclass types saved
    __rerr(ndgame.Types.DMENU_Types_ItemSubmenu == nullptr || ndgame.Types.DMENU_Types_Menu == nullptr, "Support table for the current game has not been fully set. Cannot proceed with dumper.")

    //# Read menu group name, and bitch if that fails
    char MenuGroupName[0x40] = {"Error"};
    __rerr(read_string((const char *) menuGroup.name, MenuGroupName) == -1, "Failed to read menu group name before running reversing checks on items, aborting.")
    
    

    


    //#
    //## Begin dumper by reading root menu of provided menu group
    //#
    echo("Dumping %s contents.", MenuGroupName);
    
    dmenu_menu_t menu;
    read_bytes(sizeof(dmenu_menu_t), (byte *) menuGroup.root_menu, (byte *) &menu);
    
    void * pItem = menu.FirstItem;
    __rerr(pItem == 0, "%s %s has no entries (%d).\n# Aborting.", DMENU_GetTypeAsString(menu.vPtr), menu.MenuName, pItem)




    //#
    //## General Menu-Crawling Variables
    //#
    int depth = 0;
    dmenu_menu_t * history[0x20]; // surely there's no place with a submenu depth even approaching 32, so this should be more than sufficient in size
    
    char nextIsMenu = 0;
    
    DMENU_Type_t type;
    dmenu_item_t item;
    const char * dtype;




    //#
    //## Setup detailed scanner's current config
    //#
    #define maxComponentCount 0x40
    
    // Array of offsets in the item and/or menu structures
    DMENU_ReScanner_Check_t checks[] =
    {
        { stItem, __offsetof(dmenu_item_t, UnknownInt), "UnknownInt", 0 },   
        { stItem, __offsetof(dmenu_item_t, _SelectionIndex), "_SelectionIndex", 0 },   
        { stItem, __offsetof(dmenu_item_t, _ItemCount), "_ItemCount", 0 }
        // { stMenu, __offsetof(dmenu_menu_t, Unmapped1), "Unmapped1", 0 }
    };

    unsigned foundTestMenuCount = 0;
    DMENU_ReScanner_t foundTestMenus[maxComponentCount] = {0};
    
    unsigned foundTestItemCount = 0;
    DMENU_ReScanner_t foundTestItems[maxComponentCount] = {0};

    // Amount of offsets added to the CheckOffsets array
    size_t CheckCount = sizeof(checks) / sizeof(DMENU_ReScanner_Check_t);

    // Scanner initialization array (two seems odd, but I may add more arrays depeinding on how I end up using this)
    DMENU_ReScanner_t * scnInitArr[0x2] = { foundTestMenus, foundTestItems };

    for (int i = 0; i < maxComponentCount; i++)
    {
        for (int j = 0; j < 2; j++)
        {
            scnInitArr[j][i].CheckCount = CheckCount; // Amount of checks to run (auto set based on the amount of offsets in the local CheckOffsets array)

            scnInitArr[j][i].Checks = checks;
        }
    }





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
        //## Read the new item/menu
        //#
        if (nextIsMenu)
        {
            bzero(&menu, sizeof(menu));
            DMENU_LoadMenu(pItem, &menu);

            RunScannerCheck(stMenu, foundTestMenus, &foundTestMenuCount, &menu, pItem, type, dtype);


            // Read next item pointer
            pItem = menu.FirstItem;
            nextIsMenu = 0;
        }
        else {
            bzero(&item, sizeof(item));
            DMENU_LoadItem(pItem, &item);

            RunScannerCheck(stItem, foundTestItems, &foundTestItemCount, &item, pItem, type, dtype);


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

    // Lazy bool to toggle whether we show checks that are all null
    const char showNullChecks = 0;

    //## Make sure there's anything to print in the first place
    if ((foundTestMenuCount | foundTestItemCount) == (unsigned) 0)
    {
        echo("\n# Scan finished; nothing found to print, somehow.");
        return;
    }



    //## Print discovered test menus & items
    if (foundTestMenuCount + foundTestItemCount > (unsigned) 0)
    {
        echo(
            "\n\n"
            "============================================\n"
            "#\n"
            "## Printing %d Scanner Check Values\n"
            "#\n"
            "============================================\n",
            
            foundTestMenuCount + foundTestItemCount
        );

        if (foundTestMenuCount > (unsigned) 0)
        {
            echo("Printing %d test menus...", foundTestMenuCount);
            PrintReScannerContents(foundTestMenus, foundTestMenuCount, MenuGroupName, showNullChecks);
        }
        
        if (foundTestItemCount > (unsigned) 0)
        {
            echo("Printing %d test items...", foundTestItemCount);
            PrintReScannerContents(foundTestItems, foundTestItemCount, MenuGroupName, showNullChecks);
        }
    }

    echo("Finished printing scanned contents");
}
#pragma endregion















//#
//## Region for custom menu patch functions //! write me a new region name
//#
#pragma region

int ND_PatchGame()
{
    dmenu_menu_t * pFavoritesMenu = (dmenu_menu_t *) read_ulong((unsigned long *) &ndgame.FavoritesMenu->root_menu);
    __rerrv(pFavoritesMenu < (dmenu_menu_t *) 1, 1, "Favorites menu pointer was either null, or read_ulong returned an invalid value. (read_ulong: 0x%llX)", (unsigned long) pFavoritesMenu);

    dmenu_item_t * pItem = nullptr;
    if (ndgame.Addrs.Novis != nullptr) {
        DMENU_FullCreateToggleItem(pFavoritesMenu, &pItem, "Disable All Visibility", ndgame.Addrs.Novis, nullptr);
    }
    

    if (ndgame.game_id == T2R && encode_sid(ndgame.app_ver) == V02001010)
    {
        void * DetonateAllEnemiesEventHandler = (void *) 0x16cc660;
        
        if (read_byte(DetonateAllEnemiesEventHandler) == 0x83) { // Check for patched-in temp function
            DMENU_FullCreateExecItem(pFavoritesMenu, &pItem, "Detonate All Enemies", DetonateAllEnemiesEventHandler); //! Calls patched-in function
        }
        else {
            echo("WARNING: Event handler function at 0x%llX is missing, item will not be created", DetonateAllEnemiesEventHandler);
        }

        #if 1
        dmenu_menu_t * pTestMenu;
        DMENU_FullCreateMenu(pFavoritesMenu, &pTestMenu, "Test Menu", nullptr, nullptr);
        
        dmenu_item_t * pTestItemSubmenu;
        DMENU_FullCreateItemSubmenu(pFavoritesMenu, &pTestItemSubmenu, "Test Menu...", pTestMenu, nullptr, nullptr);
        
        DMENU_FullCreateToggleItem(pTestMenu, &pItem, "Test Toggle Item", ndgame.Addrs.Novis, nullptr);

        // Push stack allocator for item creation
        PushAllocator(0x5D);

        dmenu_menu_t * pAvMenu;
        DMENU_FullCreateMenu(pFavoritesMenu, &pAvMenu, "Actor Viewer Menu", nullptr, nullptr);
        
        dmenu_item_t * pAvSubmenu;
        DMENU_FullCreateItemSubmenu(pFavoritesMenu, &pAvSubmenu, "Av Menu...", pAvMenu, nullptr, nullptr);
        
        
        // Create Small SpawnAvActor menu
        struct reg args;
        void * UnknownSpawnAvObjectMenuSmall = (void *) 0x27ad490;
        proc_set_args(&args, 0, (uintptr_t) pAvMenu, 0, 0, 0, 0, 0);
        proc_call(UnknownSpawnAvObjectMenuSmall, nullptr, &args);
        
        PopAllocator();
        #endif

        return 0;
    }
        
    return 0;
}
#pragma endregion

