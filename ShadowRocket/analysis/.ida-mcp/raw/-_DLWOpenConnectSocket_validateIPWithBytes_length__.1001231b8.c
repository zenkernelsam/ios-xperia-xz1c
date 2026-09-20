// -[DLWOpenConnectSocket validateIPWithBytes:length:] @ 0x1001231b8
bool __cdecl -[DLWOpenConnectSocket validateIPWithBytes:length:](
        DLWOpenConnectSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  unsigned int v4; // w8
  unsigned __int64 v5; // x8
  int v7; // w9
  unsigned __int64 v8; // x8
  int v10; // w8
  bool v11; // w9

  if ( !a4 )
    return 0;
  v4 = *(unsigned __int8 *)a3;
  if ( v4 >> 4 == 6 )
  {
    if ( a4 >= 0x28 )
    {
      v10 = *((unsigned __int8 *)a3 + 6);
      v11 = v10 != 17 || a4 > 0x2F;
      if ( v10 == 6 )
        return a4 > 0x3B;
      else
        return v11;
    }
    return 0;
  }
  if ( v4 >> 4 != 4 || a4 < 0x14 )
    return 0;
  v5 = 4LL * (v4 & 0x3F);
  if ( (unsigned int)v5 < 0x14 || v5 > a4 )
    return 0;
  v7 = *((unsigned __int8 *)a3 + 9);
  if ( v7 == 6 )
  {
    v8 = v5 + 20;
    return v8 <= a4;
  }
  if ( v7 == 17 )
  {
    v8 = v5 + 8;
    return v8 <= a4;
  }
  return 1;
}
