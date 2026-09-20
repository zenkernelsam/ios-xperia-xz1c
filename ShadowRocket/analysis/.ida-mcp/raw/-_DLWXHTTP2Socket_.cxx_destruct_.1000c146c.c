// -[DLWXHTTP2Socket .cxx_destruct] @ 0x1000c146c
void __cdecl -[DLWXHTTP2Socket .cxx_destruct](DLWXHTTP2Socket *self, SEL a2)
{
  objc_storeStrong((id *)&self->_map, 0);
  objc_storeStrong((id *)&self->_pingTimer, 0);
  objc_destroyWeak((id *)&self->_parentSocket);
  objc_storeStrong((id *)&self->_downloadSocket, 0);
  objc_storeStrong((id *)&self->_socket, 0);
}
