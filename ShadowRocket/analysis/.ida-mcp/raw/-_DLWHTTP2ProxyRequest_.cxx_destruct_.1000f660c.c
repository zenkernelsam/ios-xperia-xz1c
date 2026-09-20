// -[DLWHTTP2ProxyRequest .cxx_destruct] @ 0x1000f660c
void __cdecl -[DLWHTTP2ProxyRequest .cxx_destruct](DLWHTTP2ProxyRequest *self, SEL a2)
{
  objc_storeStrong((id *)&self->_policy, 0);
  objc_storeStrong((id *)&self->_path, 0);
  objc_storeStrong((id *)&self->_userAgent, 0);
  objc_storeStrong((id *)&self->_authority, 0);
  objc_storeStrong((id *)&self->_scheme, 0);
  objc_storeStrong((id *)&self->_method, 0);
  objc_storeStrong((id *)&self->_fullURL, 0);
}
