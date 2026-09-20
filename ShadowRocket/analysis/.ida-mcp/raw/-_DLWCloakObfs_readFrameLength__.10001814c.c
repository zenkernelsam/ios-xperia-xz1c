// -[DLWCloakObfs readFrameLength:] @ 0x10001814c
unsigned __int16 __cdecl -[DLWCloakObfs readFrameLength:](DLWCloakObfs *self, SEL a2, id a3)
{
  unsigned __int16 v5; // [xsp+Eh] [xbp-2h] BYREF

  v5 = 0;
  objc_msgSend(a3, "getBytes:range:", &v5, 3, 2);
  return bswap32(v5) >> 16;
}
