// -[DLWTailscaleSocket commitPendingNodeKeyRotation] @ 0x10012ef28
bool __cdecl -[DLWTailscaleSocket commitPendingNodeKeyRotation](DLWTailscaleSocket *self, SEL a2)
{
  tailscale_client *tc; // x0
  __int128 v4; // q0
  __int128 v5; // q0

  if ( self->_nodeKeyRotationPending )
  {
    tc = self->_tc;
    if ( tc )
    {
      LODWORD(tc) = tailscale_client_set_private_key(tc, self->_pendingNodePrivate);
      if ( (_DWORD)tc )
      {
        v4 = *(_OWORD *)&self->_pendingNodePrivate[16];
        *(_OWORD *)self->_keys.node_private = *(_OWORD *)self->_pendingNodePrivate;
        *(_OWORD *)&self->_keys.node_private[16] = v4;
        v5 = *(_OWORD *)&self->_pendingNodePublic[16];
        *(_OWORD *)self->_keys.node_public = *(_OWORD *)self->_pendingNodePublic;
        *(_OWORD *)&self->_keys.node_public[16] = v5;
        -[DLWTailscaleSocket savePersistentKeys](self, "savePersistentKeys");
        -[DLWTailscaleSocket clearPendingNodeKeyRotation](self, "clearPendingNodeKeyRotation");
        LOBYTE(tc) = 1;
      }
    }
  }
  else
  {
    LOBYTE(tc) = 1;
  }
  return (char)tc;
}
