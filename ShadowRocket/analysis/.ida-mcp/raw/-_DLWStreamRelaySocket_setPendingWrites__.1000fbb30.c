// -[DLWStreamRelaySocket setPendingWrites:] @ 0x1000fbb30
void __cdecl -[DLWStreamRelaySocket setPendingWrites:](DLWStreamRelaySocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_pendingWrites, a3);
}
