// -[DLWHTTP2Frame setFlag:] @ 0x1000ebca4
void __cdecl -[DLWHTTP2Frame setFlag:](DLWHTTP2Frame *self, SEL a2, unsigned __int8 a3)
{
  -[DLWHTTP2Frame setFlags:](self, "setFlags:", (unsigned int)-[DLWHTTP2Frame flags](self, "flags") | a3);
}
