#define DISABLE_PERSISTENCY

#include "$CurrentDir:Missions\\DayZCommunityOfflineMode.ChernarusPlus\\core\\BaseModuleInclude.c"

modded class CommunityOfflineClient
{
    override void OnUpdate(float timeslice)
    {
        super.OnUpdate(timeslice);

        PlayerBase player = PlayerBase.Cast(GetGame().GetPlayer());
        
        if (player)
        {
            player.SetAllowDamage(false);

            if (player.GetStaminaHandler())
            {
                player.GetStaminaHandler().SetStamina(100);
            }
            
            if (player.GetModifiersManager())
            {
                player.GetModifiersManager().DeactivateAllModifiers();
            }
        }
    }
}
  
Mission CreateCustomMission(string path)
{	
    if ( GetGame().IsServer() && GetGame().IsMultiplayer() )
        return new CommunityOfflineServer();

    return new CommunityOfflineClient();
}
