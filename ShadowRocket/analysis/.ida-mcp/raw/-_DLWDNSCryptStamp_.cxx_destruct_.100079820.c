// -[DLWDNSCryptStamp .cxx_destruct] @ 0x100079820
void __cdecl -[DLWDNSCryptStamp .cxx_destruct](DLWDNSCryptStamp *self, SEL a2)
{
  objc_storeStrong((id *)&self->_providerPublicKey, 0);
  objc_storeStrong((id *)&self->_providerName, 0);
  objc_storeStrong((id *)&self->_host, 0);
}
