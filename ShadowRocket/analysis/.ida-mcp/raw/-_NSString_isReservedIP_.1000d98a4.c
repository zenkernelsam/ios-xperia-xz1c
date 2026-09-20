// -[NSString isReservedIP] @ 0x1000d98a4
bool __cdecl -[NSString isReservedIP](NSString *self, SEL a2)
{
  _DWORD *v3; // x0
  int v4; // w9
  int v5; // w17
  int v6; // w14
  int v7; // w13
  unsigned int v8; // w19
  _DWORD *v9; // x0
  unsigned int v10; // w8
  bool v11; // zf
  bool result; // w0
  bool v13; // w10
  unsigned int v14; // w16
  bool v16; // w13
  bool v20; // w8
  int v21; // w15
  bool v22; // w9
  int v23; // w9
  char v24; // w9
  unsigned int v25; // w8
  unsigned int v26; // w8
  __int64 v27; // [xsp+8h] [xbp-28h] BYREF
  __int64 v28; // [xsp+10h] [xbp-20h]
  unsigned int v29; // [xsp+1Ch] [xbp-14h] BYREF

  v29 = 0;
  if ( !-[NSString containsString:](self, "containsString:", CFSTR(":")) )
  {
    if ( inet_pton(2, -[NSString UTF8String](objc_retainAutorelease(self), "UTF8String"), &v29) != 1 )
      return 0;
    v8 = v29;
    goto LABEL_7;
  }
  v27 = 0;
  v28 = 0;
  if ( inet_pton(30, -[NSString UTF8String](objc_retainAutorelease(self), "UTF8String"), &v27) != 1 )
    return 0;
  v3 = (_DWORD *)sub_100045F34();
  if ( !(_DWORD)v27 )
  {
    v4 = v28;
    v6 = BYTE5(v27);
    v7 = BYTE6(v27);
    if ( HIDWORD(v27) )
    {
      v5 = BYTE4(v27);
      goto LABEL_38;
    }
    if ( (_DWORD)v28 != 0xFFFF && (_DWORD)v28 != -65536 )
      goto LABEL_37;
    v8 = HIDWORD(v28);
    if ( (v3[1] & HIDWORD(v28)) == *v3 )
      return 1;
    if ( (_DWORD)v28 != -65536 )
    {
LABEL_37:
      v5 = 0;
      goto LABEL_38;
    }
    v29 = HIDWORD(v28);
LABEL_7:
    v9 = (_DWORD *)sub_100045F34();
    if ( (v9[1] & v8) != *v9 )
    {
      v10 = bswap32(v29);
      if ( (unsigned __int8)v29 <= 0xBFu )
      {
        result = 1;
        if ( (unsigned __int8)v29 > 0x7Eu )
        {
          switch ( (unsigned __int8)v29 )
          {
            case 0x7Fu:
              return result;
            case 0xA9u:
              v11 = BYTE1(v29) == 254;
              break;
            case 0xACu:
              v11 = v10 >> 20 == 2753;
              break;
            default:
              return 0;
          }
        }
        else
        {
          if ( !(_BYTE)v29 || (unsigned __int8)v29 == 10 )
            return result;
          if ( (unsigned __int8)v29 != 100 )
            return 0;
          return v10 >> 22 == 401;
        }
        return v11;
      }
      if ( (unsigned __int8)v29 > 0xDFu )
      {
        if ( (unsigned __int8)v29 > 0xEFu )
        {
          if ( (unsigned __int8)v29 == 240 || (unsigned __int8)v29 == 255 )
            return v10 >> 28 == 15;
        }
        else if ( (unsigned __int8)v29 == 224 || (unsigned __int8)v29 == 239 )
        {
          return v10 >> 28 == 14;
        }
        return 0;
      }
      if ( (unsigned __int8)v29 != 192 )
      {
        if ( (unsigned __int8)v29 == 198 )
        {
          v11 = v10 >> 17 == 25353;
          v26 = v10 >> 8;
          return v11 || v26 == 12989284;
        }
        if ( (unsigned __int8)v29 != 203 )
          return 0;
        return v10 >> 8 == 13303921;
      }
      if ( BYTE1(v29) != 168 )
      {
        v25 = v10 & 0xFFFFFF00;
        result = 1;
        if ( v25 == -1073741824 || v25 == -1073741312 || v25 == -1067949312 )
          return result;
        return 0;
      }
    }
    return 1;
  }
  v4 = v28;
  v5 = BYTE4(v27);
  v6 = BYTE5(v27);
  v7 = BYTE6(v27);
LABEL_38:
  v13 = 0;
  v14 = BYTE3(v27);
  if ( (unsigned __int8)v27 == 1 && !(BYTE1(v27) | BYTE2(v27)) && !v14 && !v5 && !v6 && !v7 )
    v13 = HIBYTE(v27) == 0;
  v16 = (unsigned __int8)v27 == 254 && BYTE1(v27) > 0xBFu;
  v20 = (unsigned __int8)v27 == 32 && BYTE1(v27) == 1 && BYTE2(v27) == 13 && v14 == 184;
  v21 = v27 | HIDWORD(v27) | v4;
  v22 = v21 == 0;
  if ( !v21 && !HIDWORD(v28) )
    return 1;
  if ( HIDWORD(v28) != 0x1000000 )
    v22 = 0;
  result = 1;
  if ( !v22 && (unsigned __int8)v27 != 255 )
  {
    v23 = v27 & 0xFE;
    if ( (unsigned __int8)v27 == 254 )
    {
      if ( v23 == 252 || (BYTE1(v27) & 0xC0) == 128 || v13 )
        return result;
      return v16 || v20;
    }
    v24 = v23 == 252 || v13;
    if ( (v24 & 1) == 0 )
      return v16 || v20;
  }
  return result;
}
