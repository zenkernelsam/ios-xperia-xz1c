// -[NSString hexToPinSHA256Data] @ 0x100125b28
id __cdecl -[NSString hexToPinSHA256Data](NSString *self, SEL a2)
{
  const char *v3; // x19
  unsigned __int64 v4; // x0
  unsigned __int64 v5; // x8
  int v6; // w10
  unsigned __int64 v7; // x11
  int v8; // w10
  unsigned __int64 v9; // x12
  int v10; // w11
  unsigned int v11; // w13
  unsigned int v12; // w14
  char v13; // w15
  char v14; // w11
  char v15; // w11
  int v16; // w12
  unsigned int v17; // w13
  unsigned int v18; // w14
  char v19; // w15
  char v20; // w12
  unsigned int v21; // w11
  __int64 v22; // x3
  _BYTE v24[32]; // [xsp+8h] [xbp-38h] BYREF

  v3 = -[NSString UTF8String](objc_retainAutorelease(self), "UTF8String");
  v4 = -[NSString length](self, "length");
  if ( v4 )
  {
    v5 = 0;
    v6 = 0;
    while ( 1 )
    {
      v7 = v6;
      if ( v4 > v6 )
      {
        do
        {
          v8 = (unsigned __int8)v3[v7];
          if ( v8 != 58 && v8 != 45 )
            break;
          ++v7;
        }
        while ( v4 > v7 );
        v6 = v7;
      }
      v9 = v6 + 1LL;
      if ( v4 < v9 )
        break;
      v10 = (unsigned __int8)v3[v7];
      v11 = v10 - 48;
      v12 = v10 - 65;
      if ( (unsigned int)(v10 - 97) >= 6 )
        v13 = 0;
      else
        v13 = v10 - 87;
      v14 = v10 - 55;
      if ( v12 > 5 )
        v14 = v13;
      if ( v11 < 0xA )
        v14 = v11;
      v15 = 16 * v14;
      v16 = (unsigned __int8)v3[v9];
      v17 = v16 - 48;
      v18 = v16 - 65;
      if ( (unsigned int)(v16 - 97) >= 6 )
        v19 = 0;
      else
        v19 = v16 - 87;
      v20 = v16 - 55;
      if ( v18 > 5 )
        v20 = v19;
      if ( v17 < 0xA )
        v20 = v17;
      v24[v5] = v20 + v15;
      v21 = v5 + 1;
      if ( v5 <= 0x1E )
      {
        v6 += 2;
        ++v5;
        if ( v4 > v6 )
          continue;
      }
      goto LABEL_28;
    }
    v21 = v5;
LABEL_28:
    v22 = v21;
  }
  else
  {
    v22 = 0;
  }
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v24, v22)));
}
