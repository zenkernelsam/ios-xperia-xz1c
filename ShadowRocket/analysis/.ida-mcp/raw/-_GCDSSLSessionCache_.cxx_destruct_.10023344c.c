// -[GCDSSLSessionCache .cxx_destruct] @ 0x10023344c size=0x30
void __cdecl -[GCDSSLSessionCache .cxx_destruct](GCDSSLSessionCache *self, SEL a2)
{
  objc_storeStrong((id *)&self->_settings, 0);
  objc_storeStrong((id *)&self->lru, 0);
}