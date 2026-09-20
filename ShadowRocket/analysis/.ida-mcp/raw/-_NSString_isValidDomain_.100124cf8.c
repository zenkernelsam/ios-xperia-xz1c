// -[NSString isValidDomain] @ 0x100124cf8
bool __cdecl -[NSString isValidDomain](NSString *self, SEL a2)
{
  NSUInteger v3; // x0
  bool v4; // w8
  NSUInteger v5; // x20
  __int64 v6; // x21
  unsigned int v7; // w24
  char v8; // w22
  __int64 v9; // x23
  unsigned int v10; // w0
  bool v11; // cc

  v3 = -[NSString length](self, "length");
  if ( v3 - 254 < 0xFFFFFFFFFFFFFF03LL )
    return 0;
  v5 = v3;
  v6 = 0;
  v7 = 0;
  v8 = 0;
  v9 = 0;
  do
  {
    v10 = -[NSString characterAtIndex:](self, "characterAtIndex:", v6);
    if ( v10 == 46 )
    {
      v8 = 0;
      if ( !v9 || v9 > 63 || v7 == 45 )
        return 0;
      v9 = 0;
    }
    else
    {
      if ( (v10 & 0xFFFFFFDF) - 65 > 0x19 )
      {
        if ( v10 != 95 )
        {
          if ( v10 == 45 )
          {
            v4 = 0;
            if ( !v9 || v5 == 1 )
              return v4;
          }
          else if ( v10 - 58 < 0xFFFFFFF6 )
          {
            return 0;
          }
        }
      }
      else
      {
        v8 |= v9 == 0;
      }
      ++v9;
    }
    ++v6;
    v7 = v10;
    --v5;
  }
  while ( v5 );
  v4 = v8 & (v10 != 45);
  if ( v9 )
    v11 = v9 < 64;
  else
    v11 = 0;
  if ( !v11 )
    return 0;
  return v4;
}
