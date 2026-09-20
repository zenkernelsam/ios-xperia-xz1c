// -[DLWServerECH .cxx_destruct] @ 0x1001a4acc
void __cdecl -[DLWServerECH .cxx_destruct](DLWServerECH *self, SEL a2)
{
  objc_storeStrong((id *)&self->_staticConfig, 0);
  objc_storeStrong((id *)&self->_cacheKey, 0);
  objc_storeStrong((id *)&self->_resolver, 0);
  objc_storeStrong((id *)&self->_lookupHost, 0);
  objc_storeStrong((id *)&self->_rawValue, 0);
}
