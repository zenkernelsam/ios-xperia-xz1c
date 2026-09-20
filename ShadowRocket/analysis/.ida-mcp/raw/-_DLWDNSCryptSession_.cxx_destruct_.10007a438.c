// -[DLWDNSCryptSession .cxx_destruct] @ 0x10007a438 size=0xc
void __cdecl -[DLWDNSCryptSession .cxx_destruct](DLWDNSCryptSession *self, SEL a2)
{
  objc_storeStrong((id *)&self->_providerPublicKey, 0);
}