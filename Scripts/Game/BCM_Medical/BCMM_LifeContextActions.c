// Native GM character context only; no separate BCM/body-bag menu.
[BaseContainerProps(), SCR_BaseContainerCustomTitleUIInfo("m_Info")]
class BCMM_AdjustPlayerLivesContextAction : SCR_SelectedEntitiesContextAction
{
 [Attribute("1")] protected int m_Change;
 [Attribute("0")] protected bool m_Reset;
 override bool CanBeShown(SCR_EditableEntityComponent selectedEntity,vector cursorWorldPosition,int flags)
 {
  return selectedEntity && selectedEntity.GetEntityType()==EEditableEntityType.CHARACTER && GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(selectedEntity.GetOwner())>0;
 }
 override bool CanBePerformed(SCR_EditableEntityComponent selectedEntity,vector cursorWorldPosition,int flags)
 {
  if(!CanBeShown(selectedEntity,cursorWorldPosition,flags))return false;
  // Server execution is checked against its actual actions component below.
  if(Replication.IsServer())return true;
  SCR_EditorManagerEntity editor=SCR_EditorManagerEntity.GetInstance();if(!editor || editor.IsLimited())return false;
  SCR_EditorModeEntity editMode=editor.FindModeEntity(EEditorMode.EDIT);return editMode && !editMode.IsLimited();
 }
 // No unscoped Perform override: only the executing native component supplies
 // its authenticated server editor context, never a client-supplied player ID.
 void BCMM_PerformFromEditor(SCR_AttributesManagerEditorComponent manager,set<SCR_EditableEntityComponent> selectedEntities)
 {
  if(!SCR_BaseGameMode.BCMM_IsSettingsEditor(manager) || !selectedEntities)return;
  SCR_BaseGameMode mode=SCR_BaseGameMode.Cast(GetGame().GetGameMode());if(!mode)return;
  foreach(SCR_EditableEntityComponent selected:selectedEntities)
   if(CanBeShown(selected,vector.Zero,0))mode.BCMM_AdjustSelectedPlayerLives(manager,selected.GetOwner(),m_Change,m_Reset);
 }
}
modded class SCR_BaseActionsEditorComponent
{
 override protected void ActionPerform(SCR_BaseEditorAction action,SCR_EditableEntityComponent hoveredEntityComponent,set<SCR_EditableEntityComponent> selectedEntityComponents,vector cursorWorldPosition,int flags,int param)
 {
  BCMM_AdjustPlayerLivesContextAction allowance=BCMM_AdjustPlayerLivesContextAction.Cast(action);
  if(!allowance){super.ActionPerform(action,hoveredEntityComponent,selectedEntityComponents,cursorWorldPosition,flags,param);return;}
  if(!Replication.IsServer())return;
  SCR_EditorManagerEntity editor=GetManager();if(!editor)return;
  SCR_EditorModeEntity editMode=editor.FindModeEntity(EEditorMode.EDIT);if(!editMode)return;
  SCR_AttributesManagerEditorComponent attributes=SCR_AttributesManagerEditorComponent.Cast(editMode.FindComponent(SCR_AttributesManagerEditorComponent));
  set<SCR_EditableEntityComponent> targets = new set<SCR_EditableEntityComponent>();
  if (selectedEntityComponents) foreach (SCR_EditableEntityComponent selected : selectedEntityComponents) targets.Insert(selected);
  if (targets.IsEmpty() && hoveredEntityComponent) targets.Insert(hoveredEntityComponent);
  allowance.BCMM_PerformFromEditor(attributes,targets);
 }
}
modded class SCR_BaseGameMode
{
 bool BCMM_AdjustSelectedPlayerLives(SCR_AttributesManagerEditorComponent manager,IEntity selected,int change,bool reset)
 {
  if(!BCMM_IsSettingsEditor(manager) || !selected || !ChimeraCharacter.Cast(selected))return false;
  if((reset && change!=0) || (!reset && change!=1 && change!=-1))return false;
  int target=GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(selected);
  PlayerController player=GetGame().GetPlayerManager().GetPlayerController(target);
  if(target<=0 || !player || player.GetControlledEntity()!=selected || !SCR_BaseGameMode.Cast(this).BCMM_AccountFor(target))return false;
  if(!SCR_BaseGameMode.Cast(this).BCMM_AdjustLives(manager,target,change,reset))return false;
  BCMM_SettingsFeedback(manager,"BCM Medical: selected player's deployment allowance updated.");return true;
 }
}

[BaseContainerProps(configRoot: true)]
class BCMM_LifePlayerListAction : SCR_PlayerListBaseAction
{
 [Attribute("1")] protected int m_iOperation;
 override bool CanBeShown(int targetPlayerId, int userPlayerId, SCR_PlayerController userPlayerController)
 {
  if (!userPlayerController || userPlayerController != GetGame().GetPlayerController()) return false;
  SCR_EditorManagerEntity editor = SCR_EditorManagerEntity.GetInstance();
  if (!editor || !editor.IsOpened() || editor.IsLimited()) return false;
  SCR_EditorModeEntity mode = editor.GetCurrentModeEntity();
  return mode && mode.GetModeType() == EEditorMode.EDIT && !mode.IsLimited() && GetGame().GetPlayerManager().IsPlayerConnected(targetPlayerId);
 }
 override bool CanBePerformed(int targetPlayerId, int userPlayerId, SCR_PlayerController userPlayerController)
 {
  return CanBeShown(targetPlayerId, userPlayerId, userPlayerController);
 }
 override void PerformAction(int targetPlayerId, int userPlayerId, SCR_PlayerController userPlayerController)
 {
  if (CanBePerformed(targetPlayerId, userPlayerId, userPlayerController))
   userPlayerController.BCMM_RequestRosterLifeChange(targetPlayerId, m_iOperation);
 }
}

modded class SCR_PlayerController
{
 void BCMM_RequestRosterLifeChange(int target, int operation)
 {
  if (this != GetGame().GetPlayerController()) return;
  SCR_PlayerDelegateEditorComponent delegates = SCR_PlayerDelegateEditorComponent.Cast(SCR_PlayerDelegateEditorComponent.GetInstance(SCR_PlayerDelegateEditorComponent));
  IEntity witness;
  if (delegates && delegates.GetDelegate(target)) witness = delegates.GetDelegate(target).GetOwner();
  if (!witness) witness = GetGame().GetPlayerManager().GetPlayerControlledEntity(target);
  RplId id = BCMM_BodyBagComponent.Id(witness);
  if (id == RplId.Invalid()) return;
  if (Replication.IsServer()) BCMM_ApplyRosterLifeChange(target, id, operation);
  else Rpc(BCMM_ApplyRosterLifeChange, target, id, operation);
 }
 [RplRpc(RplChannel.Reliable, RplRcver.Server)]
 protected void BCMM_ApplyRosterLifeChange(int target, RplId id, int operation)
 {
  if (operation < -1 || operation > 1 || !GetGame().GetPlayerManager().IsPlayerConnected(target)) return;
  IEntity witness = BCMM_BodyBagComponent.Resolve(id);
  if (!witness) return;
  SCR_EditablePlayerDelegateComponent delegate = SCR_EditablePlayerDelegateComponent.Cast(witness.FindComponent(SCR_EditablePlayerDelegateComponent));
  if (delegate)
  {
   if (delegate.GetPlayerID() != target) return;
  }
  else if (GetGame().GetPlayerManager().GetPlayerControlledEntity(target) != witness) return;
  SCR_EditorManagerCore core = SCR_EditorManagerCore.Cast(SCR_EditorManagerCore.GetInstance(SCR_EditorManagerCore));
  if (!core) return;
  SCR_EditorManagerEntity editor = core.GetEditorManager(GetPlayerId());
  if (!editor || editor.IsLimited()) return;
  SCR_EditorModeEntity editMode = editor.FindModeEntity(EEditorMode.EDIT);
  if (!editMode || editMode.IsLimited()) return;
  SCR_AttributesManagerEditorComponent manager = SCR_AttributesManagerEditorComponent.Cast(editMode.FindComponent(SCR_AttributesManagerEditorComponent));
  SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
  if (mode && mode.BCMM_AdjustLives(manager, target, operation, operation == 0))
   SCR_PlayerController.Cast(this).BCMM_SendSettingsResult("BCM Medical: player life balance updated.");
 }
}

[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class BCMM_GrantLifeEditorAttribute : SCR_BaseFloatValueHolderEditorAttribute
{
 override bool IsSerializable() { return false; }
 override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
 {
  if (!IsGameMode(item)) return null;
  return SCR_BaseEditorAttributeVar.CreateInt(0);
 }
 void BCMM_BuildLifeChoices()
 {
  m_aValues = {};
  SCR_EditorAttributeFloatStringValueHolder empty = new SCR_EditorAttributeFloatStringValueHolder();
  empty.SetName("Select player, then Save and close");
  empty.SetFloatValue(0);
  m_aValues.Insert(empty);
  SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
  if (mode)
  {
   array<int> tokens = {};
   array<string> labels = {};
   mode.BCMM_GetLifeChoices(tokens, labels);
   foreach (int i, int token : tokens)
   {
    if (!labels.IsIndexValid(i)) continue;
    SCR_EditorAttributeFloatStringValueHolder choice = new SCR_EditorAttributeFloatStringValueHolder();
    choice.SetName(labels[i]);
    choice.SetFloatValue(token);
    m_aValues.Insert(choice);
   }
  }
 }
 override int GetEntries(notnull array<ref SCR_BaseEditorAttributeEntry> outEntries)
 {
  if (!m_aValues) BCMM_BuildLifeChoices();
  return super.GetEntries(outEntries);
 }
 override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
 {

  SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(item);
  if (mode && var && SCR_BaseGameMode.BCMM_IsSettingsEditor(manager)) mode.BCMM_ChangeRosterLife(manager,var.GetInt(),1);
 }
}

[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class BCMM_RemoveLifeEditorAttribute : BCMM_GrantLifeEditorAttribute
{
 override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
 {

  SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(item);
  if (mode && var && SCR_BaseGameMode.BCMM_IsSettingsEditor(manager)) mode.BCMM_ChangeRosterLife(manager,var.GetInt(),-1);
 }
}

[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class BCMM_ResetAllLivesEditorAttribute : SCR_BaseEditorAttribute
{
 override bool IsSerializable() { return false; }
 override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
 {
  if (!IsGameMode(item)) return null;
  return SCR_BaseEditorAttributeVar.CreateBool(false);
 }
 override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
 {

  SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(item);
  if (mode && var && var.GetBool() && SCR_BaseGameMode.BCMM_IsSettingsEditor(manager)) mode.BCMM_ResetAllLives(manager);
 }
}

// Native dropdown uses array indices. Store the connection token instead so a
// disconnect/reorder cannot redirect a pending award to a different account.
class BCMM_LifePlayerDropdownUIComponent : SCR_DropdownEditorAttributeUIComponent
{
 override void Init(Widget w, SCR_BaseEditorAttribute attribute)
 {
  BCMM_GrantLifeEditorAttribute choice = BCMM_GrantLifeEditorAttribute.Cast(attribute);
  if (choice) choice.BCMM_BuildLifeChoices();
  super.Init(w, attribute);
  GetGame().GetCallqueue().CallLater(BCMM_RefreshRoster, 500, true);
 }
 protected void BCMM_RefreshRoster()
 {
  BCMM_GrantLifeEditorAttribute choice = BCMM_GrantLifeEditorAttribute.Cast(GetAttribute());
  SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
  if (!choice || !mode || !m_ComboBoxComponent || !m_comboboxData) return;
  array<int> tokens = {};
  array<string> labels = {};
  mode.BCMM_GetLifeChoices(tokens, labels);
  bool changed = m_comboboxData.GetValueCount() != tokens.Count() + 1;
  if (!changed)
   foreach (int i, int token : tokens)
    if (m_comboboxData.GetValuesEntry(i + 1).GetFloatValue() != token || m_comboboxData.GetValuesEntry(i + 1).GetName() != labels[i]) changed = true;
  if (!changed) return;

  // Preserve the connection token, never the old row index. Close an open
  // popup before replacing its rows so a click cannot land on another player.
  SCR_BaseEditorAttributeVar selected = choice.GetVariableOrCopy();
  m_ComboBoxComponent.CloseList();
  m_bInitCalled = false;
  choice.BCMM_BuildLifeChoices();
  array<ref SCR_BaseEditorAttributeEntry> entries = {};
  choice.GetEntries(entries);
  foreach (SCR_BaseEditorAttributeEntry entry : entries)
  {
   SCR_BaseEditorAttributeFloatStringValues values = SCR_BaseEditorAttributeFloatStringValues.Cast(entry);
   if (values) m_comboboxData = values;
  }
  m_ComboBoxComponent.ClearAll();
  for (int j = 0; j < m_comboboxData.GetValueCount(); j++)
   m_ComboBoxComponent.AddItem(m_comboboxData.GetValuesEntry(j).GetName());
  if (selected && selected.GetInt() != 0 && !tokens.Contains(selected.GetInt()))
   super.OnChangeInternal(m_ComboBoxComponent.GetRootWidget(), 0, 0, false);
  SetFromVar(choice.GetVariableOrCopy());
 }
 override void HandlerDeattached(Widget w)
 {
  GetGame().GetCallqueue().Remove(BCMM_RefreshRoster);
  super.HandlerDeattached(w);
 }
 override void SetFromVar(SCR_BaseEditorAttributeVar var)
 {
  if (!var || !m_ComboBoxComponent || !m_comboboxData) return;
  int index;
  for (int i = 0; i < m_comboboxData.GetValueCount(); i++)
   if (m_comboboxData.GetValuesEntry(i).GetFloatValue() == var.GetInt()) index = i;
  m_ComboBoxComponent.SetCurrentItem(index, false, false);
  m_bInitCalled = true;
 }
 override bool OnChangeInternal(Widget w, int x, int y, bool finished)
 {
  if (!m_comboboxData || x < 0 || x >= m_comboboxData.GetValueCount()) return false;
  int token = m_comboboxData.GetValuesEntry(x).GetFloatValue();
  return super.OnChangeInternal(w, token, y, finished);
 }
}






[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class BCMM_GrantAllLivesEditorAttribute : BCMM_ResetAllLivesEditorAttribute
{
 override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
 {
  SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(item);
  if (!mode || !var || !var.GetBool() || !SCR_BaseGameMode.BCMM_IsSettingsEditor(manager)) return;
  array<int> players = {};
  GetGame().GetPlayerManager().GetPlayers(players);
  foreach (int id : players) mode.BCMM_AdjustLives(manager, id, 1, false);
 }
}
modded class SCR_BaseGameMode
{
 [RplProp()] protected ref array<int> m_BCMMRosterIds = {};
 [RplProp()] protected ref array<int> m_BCMMRosterTokens = {};
 [RplProp()] protected ref array<int> m_BCMMRosterLives = {};
 protected int m_BCMMNextRosterToken;
 override void OnPlayerConnected(int playerId)
 {
  super.OnPlayerConnected(playerId);
  if (!Replication.IsServer() || m_BCMMRosterIds.Contains(playerId)) return;
  m_BCMMRosterIds.Insert(playerId);
  m_BCMMRosterTokens.Insert(++m_BCMMNextRosterToken);
  m_BCMMRosterLives.Insert(-1);
  Replication.BumpMe();
 }
 protected override void OnPlayerDisconnected(int playerId, KickCauseCode cause, int timeout)
 {
  if (Replication.IsServer())
  {
   int index=m_BCMMRosterIds.Find(playerId);
   if(index>=0){m_BCMMRosterIds.RemoveOrdered(index);m_BCMMRosterTokens.RemoveOrdered(index);m_BCMMRosterLives.RemoveOrdered(index);Replication.BumpMe();}
  }
  super.OnPlayerDisconnected(playerId,cause,timeout);
 }
 void BCMM_GetLifeChoices(out array<int> tokens, out array<string> labels)
 {
  foreach(int i,int id:m_BCMMRosterIds)
  {
   if (!m_BCMMRosterTokens.IsIndexValid(i)) continue;
   string balance = "lives pending";
   if (m_BCMMRosterLives.IsIndexValid(i) && m_BCMMRosterLives[i] >= 0)
    balance = string.Format("%1 lives left", m_BCMMRosterLives[i]);
   tokens.Insert(m_BCMMRosterTokens[i]); labels.Insert(string.Format("%1 (#%2) [%3]",GetGame().GetPlayerManager().GetPlayerName(id),id,balance));
  }
 }
 void BCMM_UpdateRosterLives(int playerId, int remaining)
 {
  if (!Replication.IsServer()) return;
  int index = m_BCMMRosterIds.Find(playerId);
  if (!m_BCMMRosterLives.IsIndexValid(index) || m_BCMMRosterLives[index] == remaining) return;
  m_BCMMRosterLives[index] = remaining;
  Replication.BumpMe();
 }
 void BCMM_ChangeRosterLife(SCR_AttributesManagerEditorComponent manager,int token,int delta)
 {
  int index=m_BCMMRosterTokens.Find(token);
  if(index<0 || !m_BCMMRosterIds.IsIndexValid(index)) return;
  int id=m_BCMMRosterIds[index];
  if(GetGame().GetPlayerManager().IsPlayerConnected(id)) SCR_BaseGameMode.Cast(this).BCMM_AdjustLives(manager,id,delta,false);
 }
}
