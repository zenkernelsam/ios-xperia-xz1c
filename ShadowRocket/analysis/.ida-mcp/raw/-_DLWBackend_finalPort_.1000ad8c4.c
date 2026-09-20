// -[DLWBackend finalPort] @ 0x1000ad8c4 size=0x4
// attributes: thunk
unsigned __int16 __cdecl -[DLWBackend finalPort](DLWBackend *self, SEL a2)
{
  return -[DLWBackend port](self, "port");
}