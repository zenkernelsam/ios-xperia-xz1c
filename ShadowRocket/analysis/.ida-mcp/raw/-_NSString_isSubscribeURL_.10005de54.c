// -[NSString isSubscribeURL] @ 0x10005de54
bool __cdecl -[NSString isSubscribeURL](NSString *self, SEL a2)
{
  int v3; // w8
  bool result; // w0
  __int16 v5; // [xsp+8h] [xbp-28h] BYREF
  __int16 v6; // [xsp+Ah] [xbp-26h]
  __int16 v7; // [xsp+Ch] [xbp-24h]
  __int16 v8; // [xsp+Eh] [xbp-22h]
  __int16 v9; // [xsp+10h] [xbp-20h]
  unsigned __int16 v10; // [xsp+12h] [xbp-1Eh]
  __int16 v11; // [xsp+14h] [xbp-1Ch]
  unsigned __int16 v12; // [xsp+16h] [xbp-1Ah]

  if ( -[NSString length](self, "length") < 9 )
    return 0;
  -[NSString getCharacters:range:](self, "getCharacters:range:", &v5, 0, 8);
  if ( v11 != 47 )
    return 0;
  if ( v9 != 115 && v9 != 83 )
  {
    if ( v9 == 58 && (v5 & 0xFFDF) == 0x48 && (v6 & 0xFFDF) == 0x54 && (v7 & 0xFFDF) == 0x54 && (v8 & 0xFFDF) == 0x50 )
    {
      v3 = v10;
      return v3 == 47;
    }
    return 0;
  }
  if ( (v5 & 0xFFDF) != 0x48 || (v6 & 0xFFDF) != 0x54 || (v7 & 0xFFDF) != 0x54 )
    return 0;
  result = 0;
  if ( (v8 & 0xFFDF) == 0x50 && v10 == 58 )
  {
    v3 = v12;
    return v3 == 47;
  }
  return result;
}
