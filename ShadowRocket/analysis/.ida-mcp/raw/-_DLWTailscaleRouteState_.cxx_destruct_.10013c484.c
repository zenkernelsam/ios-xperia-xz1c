// -[DLWTailscaleRouteState .cxx_destruct] @ 0x10013c484
void __cdecl -[DLWTailscaleRouteState .cxx_destruct](DLWTailscaleRouteState *self, SEL a2)
{
  objc_storeStrong((id *)&self->_socket, 0);
  objc_storeStrong((id *)&self->_server, 0);
}
