// -[DLWHTTP3Session nextAddress] @ 0x100058c88 size=0x4
// attributes: thunk
id __cdecl -[DLWHTTP3Session nextAddress](DLWHTTP3Session *self, SEL a2)
{
  return -[DLWMuxSession address](self, "address");
}