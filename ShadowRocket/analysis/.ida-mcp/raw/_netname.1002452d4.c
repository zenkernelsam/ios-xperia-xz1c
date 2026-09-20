// _netname @ 0x1002452d4
char *__fastcall netname(unsigned int a1, __int64 a2)
{
  __int64 v3; // x20
  int v4; // w8
  size_t v5; // x0

  v3 = bswap32(a1);
  if ( (unsigned int)v3 >> 30 == 2 )
    v4 = -65536;
  else
    v4 = -256;
  if ( (int)v3 >= 0 )
    v4 = -16777216;
  if ( v4 == -16777216 )
  {
    if ( (v3 & 0xFFFFFF) == 0 )
    {
      snprintf(byte_1008019ED, 0x100u, "%u");
      goto LABEL_16;
    }
  }
  else if ( v4 != -65536 )
  {
    goto LABEL_11;
  }
  if ( !(_WORD)v3 )
  {
    snprintf(byte_1008019ED, 0x100u, "%u.%u");
    goto LABEL_16;
  }
LABEL_11:
  if ( (_BYTE)v3 )
    snprintf(byte_1008019ED, 0x100u, "%u.%u.%u.%u");
  else
    snprintf(byte_1008019ED, 0x100u, "%u.%u.%u");
LABEL_16:
  v5 = strlen(byte_1008019ED);
  domask(&byte_1008019ED[v5], v3, a2);
  return byte_1008019ED;
}
