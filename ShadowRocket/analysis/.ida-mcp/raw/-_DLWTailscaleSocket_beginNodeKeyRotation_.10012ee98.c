// -[DLWTailscaleSocket beginNodeKeyRotation] @ 0x10012ee98
bool __cdecl -[DLWTailscaleSocket beginNodeKeyRotation](DLWTailscaleSocket *self, SEL a2)
{
  bool nodeKeyRotationPending; // w20
  __int128 v4; // q0
  NSString *registerFollowupURL; // x0

  nodeKeyRotationPending = self->_nodeKeyRotationPending;
  if ( !nodeKeyRotationPending )
  {
    v4 = *(_OWORD *)&self->_keys.node_public[16];
    *(_OWORD *)self->_registerOldNodePublic = *(_OWORD *)self->_keys.node_public;
    *(_OWORD *)&self->_registerOldNodePublic[16] = v4;
    control_generate_keypair(self->_pendingNodePrivate, self->_pendingNodePublic);
    self->_nodeKeyRotationPending = 1;
    registerFollowupURL = self->_registerFollowupURL;
    self->_registerFollowupURL = 0;
    objc_release(registerFollowupURL);
  }
  return !nodeKeyRotationPending;
}
