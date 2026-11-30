// Temporary collision state belongs to one entity. Physics handles are local:
// the engine does not permit retaining them across frames.
class BCMM_TransportCollision
{
 protected IEntity m_Entity;
 protected int m_Previous;
 protected int m_AppliedMask;
 protected int m_ControllerMask;
 protected bool m_RestoreController;
 void PreserveControllerCollision(){m_RestoreController=true;}
 protected ref array<int> m_Geometry={};
 protected ref array<string> m_GeometryNames={};
 void Apply(IEntity entity,int mask)
 {
  if(!entity)return;
  Physics current=entity.GetPhysics();if(!current){Clear();return;}
  if(entity!=m_Entity || current.GetNumGeoms()!=m_Geometry.Count())
  {
   Clear();m_Entity=entity;m_Previous=current.GetInteractionLayer();m_ControllerMask=m_Previous;
   for(int index=0;index<current.GetNumGeoms();index++)
   {
    m_Geometry.Insert(current.GetGeomInteractionLayer(index));
    m_ControllerMask=m_ControllerMask & ~current.GetGeomInteractionLayer(index);
    m_GeometryNames.Insert(current.GetGeomName(index));
   }
  }
  else
  {
   for(int index=0;index<current.GetNumGeoms();index++)
    if(current.GetGeomInteractionLayer(index)!=m_AppliedMask || current.GetGeomName(index)!=m_GeometryNames[index])
    {
     m_Geometry[index]=current.GetGeomInteractionLayer(index);m_GeometryNames[index]=current.GetGeomName(index);
    }
  }
  m_AppliedMask=mask;
  if(current.GetInteractionLayer()!=mask)current.SetInteractionLayer(mask);
 }
 void Restore(IEntity entity)
 {
  if(entity && entity==m_Entity)
  {
   Physics current=entity.GetPhysics();
   if(current && current.GetNumGeoms()==m_Geometry.Count())
   {
    // Preserve a native lifecycle change instead of overwriting it with an
    // earlier transport snapshot. Restore only geometry we still control.
    for(int index=0;index<m_Geometry.Count();index++)
     if(current.GetGeomName(index)==m_GeometryNames[index] && current.GetGeomInteractionLayer(index)==m_AppliedMask)
      current.SetGeomInteractionLayer(index,m_Geometry[index]);
    // The native unconscious controller can expose its unnamed capsule with
    // a zero geometry mask although the body still includes its collision bit.
    // Per-geometry writes discard that body-only bit. Restore it on the capsule,
    // without broadening every projectile hitbox to the full character mask.
    if(m_RestoreController && m_ControllerMask!=0 && ChimeraCharacter.Cast(entity))
    {
     for(int capsule=0;capsule<m_Geometry.Count();capsule++)
      if(m_GeometryNames[capsule].IsEmpty() && m_Geometry[capsule]==0 && current.GetGeomInteractionLayer(capsule)==0)
      {
       current.SetGeomInteractionLayer(capsule,m_ControllerMask);
       break;
      }
    }
    if(m_Geometry.IsEmpty() && current.GetInteractionLayer()==m_AppliedMask)current.SetInteractionLayer(m_Previous);
   }
  }
  Clear();
 }
 protected void Clear(){m_Entity=null;m_Geometry.Clear();m_GeometryNames.Clear();m_ControllerMask=0;}
}
