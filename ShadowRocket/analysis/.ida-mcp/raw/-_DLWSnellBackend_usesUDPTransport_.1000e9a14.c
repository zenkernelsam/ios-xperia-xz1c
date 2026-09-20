// -[DLWSnellBackend usesUDPTransport] @ 0x1000e9a14 size=0x4
// attributes: thunk
bool __cdecl -[DLWSnellBackend usesUDPTransport](DLWSnellBackend *self, SEL a2)
{
  return -[DLWSnellBackend usesQUICProxy](self, "usesQUICProxy");
}