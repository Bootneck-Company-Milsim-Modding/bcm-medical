// Distinct native equipment types keep these items out of weapon slots.
modded enum ECommonItemType
{
 BCMM_WEAPON_SLING = 686001,
 BCMM_FOLDED_STRETCHER = 686002,
 BCMM_EMPTY_BODY_BAG = 686003
}

[BaseContainerProps()]
class BCMM_SlingArea : LoadoutAreaType {}
[BaseContainerProps()]
class BCMM_StretcherArea : LoadoutAreaType {}
[BaseContainerProps()]
class BCMM_BodyBagArea : LoadoutAreaType {}

[EntityEditorProps(category: "GameScripted/Gadgets", description: "Inventory-only empty body bag")]
class BCMM_BodyBagGadgetComponentClass : SCR_GadgetComponentClass {}
class BCMM_BodyBagGadgetComponent : SCR_GadgetComponent
{
 override EGadgetType GetType() { return EGadgetType.SPECIALIST_ITEM; }
 override bool IsVisibleEquipped() { return false; }
}

[EntityEditorProps(category: "GameScripted/Gadgets", description: "Visible folded stretcher equipment")]
class BCMM_StretcherGadgetComponentClass : SCR_GadgetComponentClass {}
class BCMM_StretcherGadgetComponent : SCR_GadgetComponent
{
 override EGadgetType GetType() { return EGadgetType.SPECIALIST_ITEM; }
 override bool IsVisibleEquipped() { return true; }
}

