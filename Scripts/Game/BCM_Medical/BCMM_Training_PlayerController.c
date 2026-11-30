// Adds BCM's client-to-server request path to the standard Reforger player
// controller. The server remains authoritative over all board state and spawns.
modded class SCR_PlayerController
{
	// Requests are accepted only while the player's controlled entity is close to
	// the board, preventing remote use of a board through a forged RPC.
	protected static const float BCMM_Training_MAX_REQUEST_DISTANCE_M = 8;

	// Convert the replicated board entity to an ID that can safely cross the
	// network, then send the selected operation to the server.
	void BCMM_Training_RequestBuilderOperation(IEntity spawnerEntity, BCMM_Training_EBuilderOperation operation)
	{
		if (!spawnerEntity) return;
		RplId spawnerID = BCMM_BodyBagComponent.Id(spawnerEntity);
		if (spawnerID == RplId.Invalid()) return;
		Rpc(RpcAsk_BCMM_Training_RequestBuilderOperation, spawnerID, operation);
	}

	// Reliable server RPC. Resolve both entities again on the server and reject
	// missing, distant, or out-of-range operation requests before dispatching.
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_BCMM_Training_RequestBuilderOperation(RplId spawnerID, BCMM_Training_EBuilderOperation operation)
	{
		IEntity spawnerEntity = BCMM_BodyBagComponent.Resolve(spawnerID);
		IEntity requester = GetControlledEntity();
		if (!spawnerEntity || !requester) return;
		if (vector.Distance(requester.GetOrigin(), spawnerEntity.GetOrigin()) > BCMM_Training_MAX_REQUEST_DISTANCE_M) return;
		if (operation < BCMM_Training_EBuilderOperation.CYCLE_BODY_PART || operation > BCMM_Training_EBuilderOperation.SPAWN_CONFIGURED) return;
		BCMM_Training_SpawnerComponent spawner = BCMM_Training_SpawnerComponent.Cast(spawnerEntity.FindComponent(BCMM_Training_SpawnerComponent));
		if (spawner) spawner.RequestBuilderOperation(operation);
	}
}
