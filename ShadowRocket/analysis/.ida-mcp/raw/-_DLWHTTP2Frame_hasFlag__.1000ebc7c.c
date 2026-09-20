// -[DLWHTTP2Frame hasFlag:] @ 0x1000ebc7c
bool __cdecl -[DLWHTTP2Frame hasFlag:](DLWHTTP2Frame *self, SEL a2, unsigned __int8 a3)
{
  return (-[DLWHTTP2Frame flags](self, "flags") & a3) != 0;
}
