// -[DLWHTTP2ProxyMessage .cxx_destruct] @ 0x1000f57a4
void __cdecl -[DLWHTTP2ProxyMessage .cxx_destruct](DLWHTTP2ProxyMessage *self, SEL a2)
{
  objc_storeStrong((id *)&self->_body, 0);
  objc_storeStrong((id *)&self->_uuid, 0);
  objc_storeStrong((id *)&self->_rawHeaders, 0);
  objc_storeStrong((id *)&self->_headers, 0);
}
