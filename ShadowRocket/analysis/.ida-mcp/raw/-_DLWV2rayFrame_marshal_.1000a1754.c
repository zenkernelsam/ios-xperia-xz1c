// -[DLWV2rayFrame marshal] @ 0x1000a1754
id __cdecl -[DLWV2rayFrame marshal](DLWV2rayFrame *self, SEL a2)
{
  void *v3; // x19
  unsigned __int64 v4; // x21
  NSData *v5; // x21
  NSData *v6; // x21
  NSData *v7; // x22
  unsigned int v8; // w22
  _BYTE *v9; // x22
  NSData *v10; // x23
  NSUInteger v11; // x24
  NSData *v12; // x23
  char *v13; // x22
  unsigned int v15; // [xsp+Ch] [xbp-44h] BYREF
  unsigned __int8 v16; // [xsp+12h] [xbp-3Eh] BYREF
  char v17; // [xsp+13h] [xbp-3Dh] BYREF
  _DWORD v18[2]; // [xsp+14h] [xbp-3Ch] BYREF
  __int16 v19; // [xsp+1Eh] [xbp-32h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
  objc_msgSend(v3, "appendBytes:length:", &unk_10055F160, 2);
  v19 = bswap32(-[DLWV2rayFrame sessionId](self, "sessionId")) >> 16;
  objc_msgSend(v3, "appendBytes:length:", &v19, 2);
  objc_msgSend(v3, "appendBytes:length:", &self->_sessionStatus, 1);
  objc_msgSend(v3, "appendBytes:length:", &unk_10055F163, 1);
  if ( -[DLWV2rayFrame sessionStatus](self, "sessionStatus") == 1 )
  {
    objc_msgSend(v3, "appendBytes:length:", &self->_network, 1);
    if ( !-[DLWV2rayFrame loopback](self, "loopback") )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWV2rayFrame payload](self, "payload"));
      -[NSData getBytes:range:](v5, "getBytes:range:", &v17, 2, 1);
      objc_release(v5);
      switch ( v17 )
      {
        case 3:
          v4 = 19;
          break;
        case 2:
          v16 = 0;
          v6 = objc_retainAutoreleasedReturnValue(-[DLWV2rayFrame payload](self, "payload"));
          -[NSData getBytes:range:](v6, "getBytes:range:", &v16, 3, 1);
          objc_release(v6);
          v4 = v16 + 4LL;
          break;
        case 1:
          v4 = 7;
          break;
        default:
          v4 = 0;
          break;
      }
      v7 = objc_retainAutoreleasedReturnValue(-[DLWV2rayFrame payload](self, "payload"));
      objc_msgSend(v3, "appendBytes:length:", -[NSData bytes](objc_retainAutorelease(v7), "bytes"), v4);
      objc_release(v7);
      goto LABEL_13;
    }
    *(_DWORD *)((char *)v18 + 3) = 16777343;
    v18[0] = 2130771968;
    objc_msgSend(v3, "appendBytes:length:", v18, 7);
  }
  v4 = 0;
LABEL_13:
  if ( -[DLWV2rayFrame xudp](self, "xudp") )
  {
    v15 = bswap32(-[DLWV2rayFrame sessionId](self, "sessionId"));
    objc_msgSend(v3, "appendBytes:length:", &v15, 4);
    objc_msgSend(v3, "appendBytes:length:", &v15, 4);
  }
  v8 = bswap32((unsigned int)objc_msgSend(v3, "length") - 2) >> 16;
  *(_WORD *)objc_msgSend(objc_retainAutorelease(v3), "mutableBytes") = v8;
  v9 = objc_msgSend(objc_retainAutorelease(v3), "mutableBytes");
  v10 = objc_retainAutoreleasedReturnValue(-[DLWV2rayFrame payload](self, "payload"));
  v11 = -[NSData length](v10, "length");
  objc_release(v10);
  if ( v11 > v4 )
  {
    -[DLWV2rayFrame setOption:](self, "setOption:", 1);
    v9[5] = 1;
    v12 = objc_retainAutoreleasedReturnValue(-[DLWV2rayFrame payload](self, "payload"));
    v13 = (char *)-[NSData length](v12, "length") - v4;
    objc_release(v12);
    if ( (unsigned __int64)v13 > 0x2000 )
    {
      do
      {
        -[DLWV2rayFrame appendTodata:offset:length:](self, "appendTodata:offset:length:", v3, v4, 0x2000);
        v13 -= 0x2000;
        v4 += 0x2000LL;
      }
      while ( (unsigned __int64)v13 > 0x2000 );
      goto LABEL_20;
    }
    if ( v13 )
LABEL_20:
      -[DLWV2rayFrame appendTodata:offset:length:](self, "appendTodata:offset:length:", v3, v4, v13);
  }
  return objc_autoreleaseReturnValue(v3);
}
