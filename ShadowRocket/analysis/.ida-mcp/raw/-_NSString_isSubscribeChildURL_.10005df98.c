// -[NSString isSubscribeChildURL] @ 0x10005df98
bool __cdecl -[NSString isSubscribeChildURL](NSString *self, SEL a2)
{
  int v3; // w8
  bool result; // w0
  __int16 v5; // [xsp+8h] [xbp-28h] BYREF
  __int64 v6; // [xsp+Ah] [xbp-26h]
  unsigned __int16 v7; // [xsp+12h] [xbp-1Eh]
  __int16 v8; // [xsp+14h] [xbp-1Ch]
  unsigned __int16 v9; // [xsp+16h] [xbp-1Ah]

  if ( -[NSString length](self, "length") < 9 )
    return 0;
  -[NSString getCharacters:range:](self, "getCharacters:range:", &v5, 0, 8);
  if ( v8 != 47 )
    return 0;
  if ( v5 != 72 )
  {
    if ( v5 == 108 )
    {
      result = 0;
      if ( v6 != 0x6C00610063006FLL )
        return result;
      goto LABEL_14;
    }
    if ( v5 != 104 )
      return 0;
  }
  if ( HIWORD(v6) != 115 && HIWORD(v6) != 83 )
  {
    if ( HIWORD(v6) == 58 && (v6 & 0xFFDF) == 0x54 && (WORD1(v6) & 0xFFDF) == 0x54 && (WORD2(v6) & 0xFFDF) == 0x50 )
    {
      v3 = v7;
      return v3 == 47;
    }
    return 0;
  }
  if ( (v6 & 0xFFDF) != 0x54 || (WORD1(v6) & 0xFFDF) != 0x54 )
    return 0;
  result = 0;
  if ( (WORD2(v6) & 0xFFDF) == 0x50 )
  {
LABEL_14:
    if ( v7 != 58 )
      return result;
    v3 = v9;
    return v3 == 47;
  }
  return result;
}
