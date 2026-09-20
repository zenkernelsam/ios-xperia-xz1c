// -[DLWHTTP2Session .cxx_destruct] @ 0x1000ffd74 size=0x40
void __cdecl -[DLWHTTP2Session .cxx_destruct](DLWHTTP2Session *self, SEL a2)
{
  objc_storeStrong((id *)&self->_pingTimer, 0);
  objc_storeStrong((id *)&self->_socket, 0);
}