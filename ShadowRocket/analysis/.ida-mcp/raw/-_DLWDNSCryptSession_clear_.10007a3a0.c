// -[DLWDNSCryptSession clear] @ 0x10007a3a0 size=0x58
void __cdecl -[DLWDNSCryptSession clear](DLWDNSCryptSession *self, SEL a2)
{
  -[DLWDNSCryptSession setReady:](self, "setReady:", 0);
  sodium_memzero(self->_clientPublicKey, 0x20u);
  sodium_memzero(self->_clientSecretKey, 0x20u);
  sodium_memzero(self->_sharedKey, 0x20u);
  sodium_memzero(self->_clientMagic, 8u);
  self->_construction = 0;
}