class BCMM_ControlSliderBinding
{
 BCMM_ControlMenu Menu;
 int Row;
 void Changed(SCR_SliderComponent slider, float value) { Menu.SliderChanged(Row, value); }
}
class BCMM_ControlButtonBinding
{
 BCMM_ControlMenu Menu;
 string Name;
 void Click() { if (Menu) Menu.HandleButton(Name); }
}
// Dedicated BCM controls. The server resolves the caller's own GM manager.
class BCMM_ControlMenu : ScriptedWidgetEventHandler
{
 protected static ref BCMM_ControlMenu s_Open;
 protected Widget m_Root;
 protected ref array<ref BCMM_ControlButtonBinding> m_Bindings = {};
 protected ref array<ref BCMM_ControlSliderBinding> m_SliderBindings = {};
 protected bool m_Refreshing;
 protected int m_Category;
 protected int m_Page;
 protected int m_PlayerToken;
 protected bool m_ConfirmReset;
 protected float m_RefreshSeconds;
 protected string m_PlayerSearch;
 protected ref array<string> m_Keys = {};
 protected ref array<string> m_Labels = {};
 protected ref array<string> m_Descriptions = {};
 protected ref array<float> m_Observed = {};
 static bool Allowed()
 {
  SCR_EditorManagerEntity editor = SCR_EditorManagerEntity.GetInstance();
  if (!editor || editor.IsLimited()) return false;
  SCR_EditorModeEntity mode = editor.FindModeEntity(EEditorMode.EDIT);
  return mode && !mode.IsLimited();
 }
 static void Open(Widget parent)
 {
  if (!Allowed()) return;
  Close();
  s_Open = new BCMM_ControlMenu();
  s_Open.m_Root = GetGame().GetWorkspace().CreateWidgets("{BA941AAABCDD0101}UI/layouts/BCMM/ControlMenu.layout", parent);
  if (!s_Open.m_Root) { s_Open = null; return; }
  s_Open.BindButtons();
  s_Open.Refresh();
  GetGame().GetWorkspace().SetFocusedWidget(s_Open.m_Root.FindAnyWidget("Lives"));
 }
 protected void BindButtons()
 {
  for(int i=0;i<5;i++)
  {
   SCR_SliderComponent slider=SCR_SliderComponent.GetSliderComponent("Slider"+i.ToString(),m_Root);
   if(!slider)continue;
   BCMM_ControlSliderBinding binding=new BCMM_ControlSliderBinding();binding.Menu=this;binding.Row=i;
   m_SliderBindings.Insert(binding);slider.m_OnChanged.Insert(binding.Changed);
  }
  array<string> names = {"Close", "Lives", "Suppression", "Access", "Previous", "Next", "PlayerPrevious", "PlayerNext", "ClearSearch", "GrantPlayer", "RemovePlayer", "GrantAll", "ResetAll"};
  for (int row = 0; row < 5; row++) { names.Insert("Apply" + row.ToString()); names.Insert("Toggle" + row.ToString()); }
  foreach (string name : names)
  {
   SCR_ButtonTextComponent button = SCR_ButtonTextComponent.GetButtonText(name, m_Root);
   if (!button) continue;
   BCMM_ControlButtonBinding binding = new BCMM_ControlButtonBinding();
   binding.Menu = this; binding.Name = name;
   m_Bindings.Insert(binding); button.m_OnClicked.Insert(binding.Click);
  }
 }
 static void Close()
 {
  if (!s_Open) return;
  if (s_Open.m_Root) s_Open.m_Root.RemoveFromHierarchy();
  s_Open = null;
 }
 static void Notice(string message)
 {
  if (!s_Open) return;
  s_Open.SetText("Status", message);
  RefreshCurrent();
 }
 static void RefreshCurrent() { if (s_Open) s_Open.Refresh(); }
 static void Update(float elapsed)
 {
  if(!s_Open)return;
  if(!Allowed()){Close();return;}
  if(s_Open.m_Category==0)
  {
   EditBoxWidget search=EditBoxWidget.Cast(s_Open.m_Root.FindAnyWidget("PlayerSearch"));
   if(search && search.GetText()!=s_Open.m_PlayerSearch)
   {
    s_Open.m_PlayerSearch=search.GetText();s_Open.m_PlayerToken=0;s_Open.m_ConfirmReset=false;
    s_Open.RefreshRoster(0);
   }
  }
  s_Open.m_RefreshSeconds+=elapsed;
  if(s_Open.m_RefreshSeconds<1)return;
  s_Open.m_RefreshSeconds=0;
  // Refresh live player balances without discarding an unfinished numeric edit.
  if(s_Open.m_Category==0)s_Open.RefreshRoster(0);
 }

 protected void SetText(string name, string value)
 {
  TextWidget text = TextWidget.Cast(m_Root.FindAnyWidget(name));
  if (text) text.SetText(value);
 }
 protected void Label(string name, string value)
 {
  SCR_ButtonTextComponent button = SCR_ButtonTextComponent.GetButtonText(name, m_Root);
  if (button) button.SetText(value);
 }
 void SliderChanged(int row,float value)
 {
  if(m_Refreshing || m_Category!=1)return;
  EditBoxWidget edit=EditBoxWidget.Cast(m_Root.FindAnyWidget("Value"+row.ToString()));
  if(edit)edit.SetText(value.ToString());
 }
 protected void Refresh()
 {
  if (!Allowed()) { Close(); return; }
  m_Refreshing=true;
  m_Keys.Clear(); m_Labels.Clear(); m_Descriptions.Clear(); m_Observed.Clear();
  BCMM_ControlCatalog.Build(m_Category, m_Keys, m_Labels, m_Descriptions);
  SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
  BCMM_Settings definitions = new BCMM_Settings();
  Label("Lives", "Lives"); Label("Suppression", "Suppression"); Label("Access", "Medic access");
  Label("Close", "Close"); Label("Previous", "Previous"); Label("Next", "Next");
  array<string> tabs={"Lives","Suppression","Access"};
  foreach(int tab,string tabName:tabs) SCR_ButtonTextComponent.GetButtonText(tabName,m_Root).SetToggled(tab==m_Category,false,false,true);
  m_Root.FindAnyWidget("Roster").SetVisible(m_Category == 0);
  RefreshRoster(0);
  int pages = Math.Max(1, Math.Ceil(m_Keys.Count() / 5.0));
  m_Page = Math.Clamp(m_Page, 0, pages - 1);
  m_Root.FindAnyWidget("Previous").SetEnabled(m_Page>0);
  m_Root.FindAnyWidget("Next").SetEnabled(m_Page<pages-1);
  SetText("Page", string.Format("Page %1 / %2", m_Page + 1, pages));
  for (int row = 0; row < 5; row++)
  {
   int index = m_Page * 5 + row;
   Widget container = m_Root.FindAnyWidget("Row" + row.ToString());
   container.SetVisible(index < m_Keys.Count());
   if (index >= m_Keys.Count()) continue;
   BCMM_SettingDefinition definition = definitions.Definition(definitions.IndexOf(m_Keys[index]));
   float value = mode.BCMM_ReadSetting(m_Keys[index]);
   m_Observed.Insert(value);
   SetText("Name" + row.ToString(), m_Labels[index]);
   SetText("Description" + row.ToString(), m_Descriptions[index]);
   EditBoxWidget edit = EditBoxWidget.Cast(container.FindAnyWidget("Value" + row.ToString()));
   if (edit) edit.SetText(value.ToString());
   Label("Apply" + row.ToString(), "Save");
   Label("Toggle" + row.ToString(), "Off");
   if (value > 0.5) Label("Toggle" + row.ToString(), "On");
   bool useSlider=m_Category==1 && !definition.Toggle;
   Widget sliderRoot=container.FindAnyWidget("Slider"+row.ToString());sliderRoot.SetVisible(useSlider);
   SCR_SliderComponent slider=SCR_SliderComponent.GetSliderComponent("Slider"+row.ToString(),container);
   if(useSlider && slider){slider.SetSliderSettings(definition.Minimum,definition.Maximum,definition.Step,"%1");slider.SetValue(value,false);}
   container.FindAnyWidget("ValueBackground"+row.ToString()).SetVisible(!definition.Toggle && !useSlider);
   container.FindAnyWidget("ValueBorder"+row.ToString()).SetVisible(!definition.Toggle && !useSlider);
   container.FindAnyWidget("Value" + row.ToString()).SetVisible(!definition.Toggle && !useSlider);
   container.FindAnyWidget("Apply" + row.ToString()).SetVisible(!definition.Toggle);
   container.FindAnyWidget("Toggle" + row.ToString()).SetVisible(definition.Toggle);
   SetText("Range" + row.ToString(), string.Format("Range %1 - %2 | step %3", definition.Minimum, definition.Maximum, definition.Step));
  }
  m_Refreshing=false;
 }
 protected void RefreshRoster(int direction)
 {
  array<int> tokens = {}; array<string> labels = {};
  SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
  if (mode) mode.BCMM_GetLifeChoices(tokens, labels);
  FilterPlayers(m_PlayerSearch,tokens,labels);
  int index = tokens.Find(m_PlayerToken);
  if (index < 0) index = 0;
  else if (direction != 0 && !tokens.IsEmpty()) index = (index + direction + tokens.Count()) % tokens.Count();
  m_PlayerToken = 0;
  string selected = "No connected player available";
  if(!m_PlayerSearch.IsEmpty())selected="No players match your search";
  if (tokens.IsIndexValid(index)) { m_PlayerToken = tokens[index]; selected = labels[index]; }
  SetText("PlayerName", selected);
  string matches=string.Format("%1 matches",tokens.Count());if(tokens.Count()==1)matches="1 match";
  SetText("PlayerMatches",matches);
  Label("ClearSearch","Clear");
  m_Root.FindAnyWidget("GrantPlayer").SetEnabled(m_PlayerToken>0);
  m_Root.FindAnyWidget("RemovePlayer").SetEnabled(m_PlayerToken>0);
  m_Root.FindAnyWidget("PlayerPrevious").SetEnabled(tokens.Count()>1);
  m_Root.FindAnyWidget("PlayerNext").SetEnabled(tokens.Count()>1);
  Label("PlayerPrevious", "< Player"); Label("PlayerNext", "Player >");
  Label("GrantPlayer", "Add one life"); Label("RemovePlayer", "Remove one life");
  Label("GrantAll", "Add one to all players"); Label("ResetAll", "Reset all players");
  if (m_ConfirmReset) Label("ResetAll", "Confirm reset all");
 }
 // Filter the display name only; balances and connection IDs are not names.
 static void FilterPlayers(string query,array<int> tokens,array<string> labels)
 {
  query.TrimInPlace();query.ToLower();
  if(query.IsEmpty())return;
  for(int i=labels.Count()-1;i>=0;i--)
  {
   string name=labels[i];int suffix=name.LastIndexOf(" (#");
   if(suffix>=0)name=name.Substring(0,suffix);
   name.ToLower();
   if(!name.Contains(query)){labels.Remove(i);tokens.Remove(i);}
  }
 }
 bool HandleButton(string name)
 {
  if (!Allowed()) { Close(); return false; }
  if(name=="ClearSearch")
  {
   EditBoxWidget.Cast(m_Root.FindAnyWidget("PlayerSearch")).SetText("");
   m_PlayerSearch="";m_PlayerToken=0;m_ConfirmReset=false;RefreshRoster(0);return true;
  }
  if (name == "PlayerPrevious" || name == "PlayerNext")
  {
   int direction = 1; if (name == "PlayerPrevious") direction = -1;
   m_ConfirmReset = false; RefreshRoster(direction); return true;
  }
  if (name == "GrantPlayer" || name == "RemovePlayer" || name == "GrantAll" || name == "ResetAll")
  {
   // Read the field again for clicks arriving before the next menu update.
   EditBoxWidget search=EditBoxWidget.Cast(m_Root.FindAnyWidget("PlayerSearch"));
   if(search && search.GetText()!=m_PlayerSearch)
   {
    m_PlayerSearch=search.GetText();m_PlayerToken=0;m_ConfirmReset=false;RefreshRoster(0);
   }
   if((name=="GrantPlayer" || name=="RemovePlayer") && m_PlayerToken<=0)return true;
   if (name == "ResetAll" && !m_ConfirmReset) { m_ConfirmReset = true; RefreshRoster(0); return true; }
   int operation = 1;
   if (name == "RemovePlayer") operation = -1;
   if (name == "GrantAll") operation = 2;
   if (name == "ResetAll") operation = 3;
   SCR_PlayerController caller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
   if (caller) caller.BCMM_RequestControlLives(m_PlayerToken, operation);
   m_ConfirmReset = false; RefreshRoster(0); return true;
  }
  if (name == "Close") { Close(); return true; }
  if (name == "Lives" || name == "Suppression" || name == "Access")
  {
   m_Category = 0;
   if (name == "Suppression") m_Category = 1;
   if (name == "Access") m_Category = 2;
   m_Page = 0; m_ConfirmReset = false; Refresh(); return true;
  }
  if (name == "Previous") { m_Page--; Refresh(); return true; }
  if (name == "Next") { m_Page++; Refresh(); return true; }
  for (int row = 0; row < 5; row++)
  {
   bool toggle = name == "Toggle" + row.ToString();
   if (!toggle && name != "Apply" + row.ToString()) continue;
   int index = m_Page * 5 + row;
   if (!m_Keys.IsIndexValid(index) || !m_Observed.IsIndexValid(row)) return true;
   float value;
   if (toggle) value = 1 - m_Observed[row];
   else
   {
    EditBoxWidget edit = EditBoxWidget.Cast(m_Root.FindAnyWidget("Value" + row.ToString()));
    if (!edit) return true;
    string input = edit.GetText();
    int parsed;
    value = input.ToFloat(0, 0, parsed);
    if (parsed != input.Length() || parsed == 0) { SetText("Status", "Enter a number within the displayed range."); return true; }
   }
   BCMM_Settings definitions = new BCMM_Settings();
   if (!definitions.Definition(definitions.IndexOf(m_Keys[index])).Accepts(value))
   { SetText("Status", "Value must match the displayed range and step."); return true; }
   SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
   SetText("Status", "Saving on server...");
   if (player) player.BCMM_RequestControlSetting(m_Keys[index], value, m_Observed[row]);
   return true;
  }
  return false;
 }
}
modded class PauseMenuUI
{
 override void OnMenuOpen()
 {
  super.OnMenuOpen();
  if (!BCMM_ControlMenu.Allowed()) return;
  Widget anchor = GetRootWidget().FindAnyWidget("Continue");
  if (!anchor) return;
  Widget button = GetGame().GetWorkspace().CreateWidgets("{9ECCD201BCF07E95}UI/layouts/Menus/PauseMenu/PauseMenuButton.layout", anchor.GetParent());
  if (!button) return;
  button.SetName("BCMControlsButton");
  // Layout children follow Z order. Leave the native Exit entry at the bottom.
  int order=0;int afterRestart=1;
  array<Widget> siblings={};
  Widget sibling=anchor.GetParent().GetChildren();
  while(sibling){if(sibling!=button)siblings.Insert(sibling);sibling=sibling.GetSibling();}
  foreach(Widget entry:siblings)
  {
   entry.SetZOrder(order);if(entry.GetName()=="Restart")afterRestart=order+1;order+=2;
  }
  button.SetZOrder(afterRestart);
  SCR_ButtonTextComponent component = SCR_ButtonTextComponent.Cast(button.FindHandler(SCR_ButtonTextComponent));
  if (component) { component.SetText("BCM Admin"); component.m_OnClicked.Insert(BCMM_OpenControls); }
 }
 protected void BCMM_OpenControls() { BCMM_ControlMenu.Open(GetRootWidget()); }
 override void OnMenuUpdate(float tDelta) { super.OnMenuUpdate(tDelta); BCMM_ControlMenu.Update(tDelta); }
 override void OnMenuClose() { BCMM_ControlMenu.Close(); super.OnMenuClose(); }
}
modded class SCR_PlayerController
{
 void BCMM_RequestControlLives(int token, int operation)
 {
  if (GetGame().GetPlayerController() == this) Rpc(BCMM_ControlLivesRequest, token, operation);
 }
 [RplRpc(RplChannel.Reliable, RplRcver.Server)]
 protected void BCMM_ControlLivesRequest(int token, int operation)
 {
  if (operation != -1 && operation != 1 && operation != 2 && operation != 3) return;
  SCR_EditorManagerCore core = SCR_EditorManagerCore.Cast(SCR_EditorManagerCore.GetInstance(SCR_EditorManagerCore));
  if (!core) return;
  SCR_EditorManagerEntity editor = core.GetEditorManager(GetPlayerId());
  if (!editor || editor.IsLimited()) return;
  SCR_EditorModeEntity editMode = editor.FindModeEntity(EEditorMode.EDIT);
  if (!editMode || editMode.IsLimited()) return;
  SCR_AttributesManagerEditorComponent manager = SCR_AttributesManagerEditorComponent.Cast(editMode.FindComponent(SCR_AttributesManagerEditorComponent));
  SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
  if (!mode || !SCR_BaseGameMode.BCMM_IsSettingsEditor(manager)) return;
  if (operation == 3) mode.BCMM_ResetAllLives(manager);
  else if (operation == 2)
  {
   array<int> players = {}; GetGame().GetPlayerManager().GetPlayers(players);
   foreach (int id : players) mode.BCMM_AdjustLives(manager, id, 1, false);
  }
  else
  {
   array<int> tokens = {}; array<string> labels = {};
   mode.BCMM_GetLifeChoices(tokens, labels);
   if (!tokens.Contains(token)) { SCR_PlayerController.Cast(this).BCMM_SendSettingsResult("Player disconnected. Select a current player."); return; }
   mode.BCMM_ChangeRosterLife(manager, token, operation);
  }
  SCR_PlayerController.Cast(this).BCMM_SendSettingsResult("BCM life action processed. Refresh the player selection to view current balances.");
 }

 void BCMM_RequestControlSetting(string key, float value, float expected)
 {
  if (GetGame().GetPlayerController() == this) Rpc(BCMM_ControlSettingRequest, key, value, expected);
 }
 [RplRpc(RplChannel.Reliable, RplRcver.Server)]
 protected void BCMM_ControlSettingRequest(string key, float value, float expected)
 {
  if (!BCMM_ControlCatalog.Contains(key)) return;
  SCR_EditorManagerCore core = SCR_EditorManagerCore.Cast(SCR_EditorManagerCore.GetInstance(SCR_EditorManagerCore));
  if (!core) return;
  SCR_EditorManagerEntity editor = core.GetEditorManager(GetPlayerId());
  if (!editor || editor.IsLimited()) return;
  SCR_EditorModeEntity editMode = editor.FindModeEntity(EEditorMode.EDIT);
  if (!editMode || editMode.IsLimited()) return;
  SCR_AttributesManagerEditorComponent manager = SCR_AttributesManagerEditorComponent.Cast(editMode.FindComponent(SCR_AttributesManagerEditorComponent));
  SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
  if (!mode || !SCR_BaseGameMode.BCMM_IsSettingsEditor(manager)) return;
  if (Math.AbsFloat(mode.BCMM_ReadSetting(key) - expected) > 0.00001)
  {
   mode.BCMM_SendCurrentSettings(this);
   SCR_PlayerController.Cast(this).BCMM_SendSettingsResult("Another GM changed this setting. Values refreshed; please try again.");
   return;
  }
  mode.BCMM_ChangeSetting(key, value, manager);
 }
}
