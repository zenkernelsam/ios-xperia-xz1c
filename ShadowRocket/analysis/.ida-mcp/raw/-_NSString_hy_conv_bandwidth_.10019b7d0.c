// -[NSString hy_conv_bandwidth] @ 0x10019b7d0
id __cdecl -[NSString hy_conv_bandwidth](NSString *self, SEL a2)
{
  unsigned __int64 v3; // x0
  unsigned __int64 v4; // x19
  char *v5; // x20
  __darwin_ct_rune_t v6; // w0
  __uint32_t v7; // w0
  unsigned int v8; // w8
  __int64 v9; // x8
  char *__endptr; // [xsp+8h] [xbp-28h] BYREF

  if ( !-[NSString length](self, "length") )
    return objc_autoreleaseReturnValue(CFSTR("auto"));
  __endptr = 0;
  v3 = strtoull(-[NSString UTF8String](objc_retainAutorelease(self), "UTF8String"), &__endptr, 10);
  if ( !v3 )
    return objc_autoreleaseReturnValue(CFSTR("auto"));
  v4 = v3;
  v5 = __endptr;
  if ( __endptr )
  {
    do
    {
      v6 = *v5;
      if ( v6 < 0 )
        v7 = __maskrune(v6, 0x4000u);
      else
        v7 = _DefaultRuneLocale.__runetype[v6] & 0x4000;
      ++v5;
    }
    while ( v7 );
    v8 = (unsigned __int8)*(v5 - 1);
    if ( v8 > 0x6C )
    {
      if ( v8 != 109 && (v8 == 112 || v8 == 116) )
      {
        v9 = 125000000000LL;
        goto LABEL_21;
      }
LABEL_18:
      v9 = 125000;
      goto LABEL_21;
    }
    if ( v8 != 98 )
    {
      if ( v8 == 103 )
      {
        v9 = 125000000;
        goto LABEL_21;
      }
      if ( v8 == 107 )
      {
        v9 = 125;
LABEL_21:
        v4 *= v9;
        return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%llu"), v4)));
      }
      goto LABEL_18;
    }
    v4 >>= 3;
  }
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%llu"), v4)));
}
