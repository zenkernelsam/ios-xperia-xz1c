// -[NSString decodeInAddrArpa] @ 0x10018cef8
id __cdecl -[NSString decodeInAddrArpa](NSString *self, SEL a2)
{
  const char *v3; // x19
  NSUInteger v4; // x0
  __int64 v5; // x12
  __int64 v6; // x11
  __int64 v7; // x10
  __int64 v8; // x9
  unsigned __int8 *v9; // x8
  int v10; // w9
  int v11; // w11
  int v12; // w12
  int v14; // [xsp+2Ch] [xbp-14h]

  v3 = -[NSString UTF8String](objc_retainAutorelease(self), "UTF8String");
  v4 = -[NSString length](self, "length");
  v5 = 0;
  v6 = 0;
  v7 = 0;
  v8 = 0;
  v9 = (unsigned __int8 *)&v3[v4 - 14];
  v14 = 0;
  if ( v9 >= (unsigned __int8 *)v3 )
  {
    v10 = 0;
    v11 = 1;
    do
    {
      v12 = *v9;
      if ( v12 == 46 )
      {
        if ( ++v10 == 4 )
          break;
        v11 = 1;
      }
      else
      {
        *((_BYTE *)&v14 + v10) += (v12 - 48) * v11;
        v11 *= 10;
      }
      --v9;
    }
    while ( v9 >= (unsigned __int8 *)v3 );
    v8 = (unsigned __int8)v14;
    v7 = BYTE1(v14);
    v6 = BYTE2(v14);
    v5 = HIBYTE(v14);
  }
  return +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("%u.%u.%u.%u"),
           v8,
           v7,
           v6,
           v5);
}
