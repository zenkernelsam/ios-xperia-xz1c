// -[DLWCloakObfs .cxx_destruct] @ 0x1000187dc
void __cdecl -[DLWCloakObfs .cxx_destruct](DLWCloakObfs *self, SEL a2)
{
  objc_storeStrong((id *)&self->_sequenceIds, 0);
  objc_storeStrong((id *)&self->_x25519KeyShare, 0);
  objc_storeStrong((id *)&self->_sni, 0);
  objc_storeStrong((id *)&self->_sharedSecret, 0);
  objc_storeStrong((id *)&self->_sessionId, 0);
  objc_storeStrong((id *)&self->_random, 0);
  objc_storeStrong((id *)&self->_serverName, 0);
  objc_storeStrong((id *)&self->_fullRaw, 0);
}
