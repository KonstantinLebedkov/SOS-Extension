Scriptname SOSAE_SKSE Hidden

String Function GetActorAddonName(Actor akActor) Global Native
Int Function GetActorRank(Actor akActor) Global Native
Armor Function GetActorAddonArmor(Actor akActor) Global Native
Bool Function SetActorAddonName(Actor akActor, String asAddonName) Global Native
Bool Function SetActorRank(Actor akActor, Int aiRank) Global Native
Bool Function SetActorAddonArmor(Actor akActor, Armor akArmor) Global Native

String[] Function GetAddonNames() Global Native
Armor Function GetAddonArmor(String asName) Global Native
Bool Function SetAddonEnabled(String asName, Bool abEnabled) Global Native
Bool Function SetAddonRaceRule(String asName, Race akRace, Int aiRank, Int aiChance, Bool abEnabled) Global Native
Bool Function IsArmorRevealing(Armor akArmor) Global Native
Bool Function SetArmorRevealing(Armor akArmor, Bool abRevealing) Global Native
