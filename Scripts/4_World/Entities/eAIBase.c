// =====================================================================
// BNBLootMarker - eAIBase.c
//
// Override of Expansion's eAIBase. Adds three behaviors:
//   1. EEKilled        -> on death, if killed by a player, drop a server marker
//   2. EEItemDetached  -> on first item looted, remove the marker
//   3. EEDelete        -> fallback cleanup, if marker still active when corpse despawns
//
// "modded class" is Enforce Script's preferred mechanism for adding to
// an existing class without subclassing. The engine grafts our methods
// onto every eAIBase instance at compile time. No inheritance dance.
// =====================================================================

modded class eAIBase
{
    // Per-corpse state. Empty string = no marker active for this corpse.
    // Stored on the entity itself so lifetime is automatically tied to
    // the corpse. No global state map to maintain.
    protected string m_BNBLootMarkerUID = "";
    static const ref array<string> IGNORED_SLOTS = {"LeftHand", "RightHand"};
    
    // -----------------------------------------------------------------
    // EEKilled - this AI just died.
    // 'killer' is whatever delivered the killing blow:
    //   - melee: the attacking player
    //   - gunshot: the weapon (climb hierarchy to find shooter)
    //   - environment: world geometry, vehicle, etc.
    // -----------------------------------------------------------------
    override void EEKilled(Object killer)
    {
        // ALWAYS call super first. Expansion's eAIBase has its own death
        // handling (corpse setup, loot drops, AI deregistration). Breaking
        // that chain breaks Expansion AI in subtle, terrible ways.
        super.EEKilled(killer);
        
        // Server-side only. EEKilled fires on the server AND every client
        // that has this entity in its network bubble. Without this guard,
        // we'd attempt N marker creations.
        if (!GetGame().IsServer())
            return;
        
        // Walk the killer hierarchy to find the player ultimately responsible.
        PlayerBase killerPlayer = ResolvePlayerKiller(killer);
        if (!killerPlayer)
            return;
        
        // Skip AI-vs-AI kills (Expansion faction wars). We only mark
        // kills made by real human players.
        if (eAIBase.Cast(killerPlayer))
            return;
        
        // Build the human-readable marker name shown on map hover.
        // Defensive: GetIdentity() can return null in edge cases.
        PlayerIdentity killerIdentity = killerPlayer.GetIdentity();
        string killerName = "Unknown";
        if (killerIdentity)
            killerName = killerIdentity.GetName();
        string markerName = killerName + "'s kill";
        
        // ARGB color - bright orange, distinct from the dark red that
        // Expansion's vanilla death marker uses.
        int markerColor = ARGB(255, 255, 165, 0);
        
        // Get the marker module singleton. If null, Expansion isn't
        // properly loaded and we can't do anything. Bail loudly.
        ExpansionMarkerModule markerModule = ExpansionMarkerModule.GetModuleInstance();
        if (!markerModule)
        {
            Print("[BNBLootMarker] ExpansionMarkerModule unavailable, can't create marker");
            m_BNBLootMarkerUID = "";
            return;
        }
        
        // Drop the marker. Set3D=true so it floats in the world AND
        // shows on the M-key map.
        // CreateServerMarker args, in order:
        //   name        - hover label
        //   icon        - Expansion's curated icon name
        //   position    - where the AI fell
        //   color       - ARGB
        //   marker3D    - true = 3D world AND map; false = map only
        //   uid         - our pre-generated identifier for cleanup
        // We omit the optional UID parameter (last arg) and let Expansion
        // generate one internally - turns out passing m_BNBLootMarkerUID
        // directly trips the script compiler. We'll pull the generated
        // UID out of the returned marker object below.

        // NOTE: MUST be one line, parser breaks on multi-line. We've hit this twice. Don't reformat.
        ExpansionMarkerData marker = markerModule.CreateServerMarker(markerName, "Skull 3", GetPosition(), markerColor, true);
        
        // If creation failed (server has Expansion server markers disabled,
        // settings broken, etc.), bail without setting our UID.
        if (!marker)
        {
            Print("[BNBLootMarker] CreateServerMarker returned null - server markers may be disabled in Expansion settings");
            m_BNBLootMarkerUID = "";
            return;
        }
        
        // Capture the UID Expansion generated. We'll use this to find
        // and remove the marker later in EEItemDetached / EEDelete.
        m_BNBLootMarkerUID = marker.GetUID();
        
        // Debug: confirm we successfully placed a marker.
        Print("[BNBLootMarker] Placed marker " + m_BNBLootMarkerUID + " for " + killerName + " at " + GetPosition());
    }
    
    // -----------------------------------------------------------------
    // EEItemDetached - item left this entity's inventory. Primary cleanup.
    // -----------------------------------------------------------------
    override void EEItemDetached(EntityAI item, string slot_name)
    {
        super.EEItemDetached(item, slot_name);
        
        if (!GetGame().IsServer())
            return;

        // On death, enemies drop the gun they're currently holding - which causes a false
        // loot event and would remove the marker almost instantly
        foreach (string slot : IGNORED_SLOTS) {
            if (slot == slot_name) {
                Print("[BNBLootMarker] Found an ignored slot - not removing marker");
                return; 
            }
        }
        
        // Only act on the first detach. After we clear the UID below,
        // subsequent loot operations are no-ops on this corpse.
        if (m_BNBLootMarkerUID == "")
            return;
        
        ExpansionMarkerModule markerModule = ExpansionMarkerModule.GetModuleInstance();
        if (markerModule) {
            markerModule.RemoveServerMarker(m_BNBLootMarkerUID);
            // Debug: confirm cleanup fired on first loot.
            Print("[BNBLootMarker] Removed marker " + m_BNBLootMarkerUID + " (item looted: " + slot_name + ")");
        }
        
        // Clear UID so EEDelete doesn't redundantly try to remove the same marker.
        m_BNBLootMarkerUID = "";
    }
    
    // -----------------------------------------------------------------
    // EEDelete - entity is being removed from world. Fallback cleanup
    // for corpses that despawn without anyone looting them (empty
    // corpses, abandoned ones in remote areas).
    // -----------------------------------------------------------------
    override void EEDelete(EntityAI parent)
    {
        super.EEDelete(parent);
        
        if (!GetGame().IsServer())
            return;
        
        // Only act if marker is still active (not already cleaned up by EEItemDetached).
        if (m_BNBLootMarkerUID == "")
            return;
        
        ExpansionMarkerModule markerModule = ExpansionMarkerModule.GetModuleInstance();
        if (markerModule) {
            markerModule.RemoveServerMarker(m_BNBLootMarkerUID);

            // Debug: confirm fallback cleanup fired on corpse despawn.
            Print("[BNBLootMarker] Removed marker " + m_BNBLootMarkerUID + " (corpse despawned)");
        }

        
        m_BNBLootMarkerUID = "";
    }
    
    // -----------------------------------------------------------------
    // ResolvePlayerKiller - walk the ownership chain to find the player
    // ultimately responsible for the kill.
    //
    // Examples:
    //   melee:   killer = PlayerBase                       -> direct return
    //   gunshot: killer = WeaponBase                       -> climb to player
    //   nested:  killer = ammo -> magazine -> weapon -> player
    //
    // Returns null if no player is in the chain (environmental kills,
    // AI-only chains, etc.) - callers MUST handle null.
    // -----------------------------------------------------------------
    protected PlayerBase ResolvePlayerKiller(Object killer)
    {
        // Direct hit: killer is already a player.
        PlayerBase player = PlayerBase.Cast(killer);
        if (player)
            return player;
        
        // Indirect: climb the hierarchy. Safety bound prevents infinite
        // loops in the (theoretically impossible) case of a cycle.
        EntityAI ent = EntityAI.Cast(killer);
        int maxDepth = 10;
        while (ent && maxDepth > 0)
        {
            EntityAI parent = ent.GetHierarchyParent();
            if (!parent)
                break;
            
            player = PlayerBase.Cast(parent);
            if (player)
                return player;
            
            ent = parent;
            maxDepth--;
        }
        
        return null;
    }
};