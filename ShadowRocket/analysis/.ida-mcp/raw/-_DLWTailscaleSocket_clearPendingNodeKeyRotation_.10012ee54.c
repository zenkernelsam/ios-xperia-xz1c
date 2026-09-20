// -[DLWTailscaleSocket clearPendingNodeKeyRotation] @ 0x10012ee54
void __cdecl -[DLWTailscaleSocket clearPendingNodeKeyRotation](DLWTailscaleSocket *self, SEL a2)
{
  self->_nodeKeyRotationPending = 0;
  *(_OWORD *)self->_pendingNodePrivate = 0u;
  *(_OWORD *)&self->_pendingNodePrivate[16] = 0u;
  *(_OWORD *)self->_pendingNodePublic = 0u;
  *(_OWORD *)&self->_pendingNodePublic[16] = 0u;
  *(_OWORD *)self->_registerOldNodePublic = 0u;
  *(_OWORD *)&self->_registerOldNodePublic[16] = 0u;
}
