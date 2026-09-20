// -[NSString fakeIPv4ToIPv6] @ 0x100124e10
id __cdecl -[NSString fakeIPv4ToIPv6](NSString *self, SEL a2)
{
  const char *v2; // x0
  int v3; // w8
  int v4; // w8
  int v5; // w10
  int v6; // t1
  int v7; // w10
  int v8; // w9
  const char *v9; // x0
  char v10; // w10
  int v11; // t1
  int v12; // w10
  int v13; // w11
  int v14; // t1
  char v15; // w12
  int v16; // w11
  unsigned __int8 *v17; // x13
  int v18; // t1

  v2 = -[NSString UTF8String](objc_retainAutorelease(self), "UTF8String");
  v3 = *(unsigned __int8 *)v2;
  if ( v3 == 46 )
  {
    v4 = 0;
  }
  else
  {
    v5 = 0;
    do
    {
      v6 = *(unsigned __int8 *)++v2;
      v5 = 10 * v5 + (char)v3 - 48;
      LOBYTE(v3) = v6;
    }
    while ( v6 != 46 );
    v4 = v5 << 8;
  }
  v7 = *((unsigned __int8 *)v2 + 1);
  if ( v7 == 46 )
  {
    v8 = 0;
  }
  else
  {
    v8 = 0;
    do
    {
      v8 = 10 * v8 + (char)v7 - 48;
      v7 = *((unsigned __int8 *)v2++ + 2);
    }
    while ( v7 != 46 );
  }
  v11 = *((unsigned __int8 *)v2 + 2);
  v9 = v2 + 2;
  v10 = v11;
  if ( v11 == 46 )
  {
    v12 = 0;
  }
  else
  {
    v13 = 0;
    do
    {
      v13 = 10 * v13 + v10 - 48;
      v14 = *(unsigned __int8 *)++v9;
      v10 = v14;
    }
    while ( v14 != 46 );
    v12 = v13 << 8;
  }
  v15 = v9[1];
  if ( v15 )
  {
    v16 = 0;
    v17 = (unsigned __int8 *)(v9 + 2);
    do
    {
      v16 = 10 * v16 + v15 - 48;
      v18 = *v17++;
      v15 = v18;
    }
    while ( v18 );
  }
  else
  {
    v16 = 0;
  }
  return +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("::ffff:0:%x:%x"),
           v8 | (unsigned int)v4,
           v16 | (unsigned int)v12);
}
