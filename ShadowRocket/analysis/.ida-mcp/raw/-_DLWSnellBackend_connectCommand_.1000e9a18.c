// -[DLWSnellBackend connectCommand] @ 0x1000e9a18 size=0x40
unsigned __int8 __cdecl -[DLWSnellBackend connectCommand](DLWSnellBackend *self, SEL a2)
{
  unsigned __int8 v3; // w8
  unsigned __int8 result; // w0

  v3 = -[DLWSnellBackend usesSessionCrypto](self, "usesSessionCrypto");
  result = 5;
  if ( (v3 & 1) == 0 )
  {
    if ( self->version == 2 )
      return 5;
    else
      return 1;
  }
  return result;
}