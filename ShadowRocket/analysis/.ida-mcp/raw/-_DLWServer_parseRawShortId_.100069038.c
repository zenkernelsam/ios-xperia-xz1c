// -[DLWServer parseRawShortId] @ 0x100069038
id __cdecl -[DLWServer parseRawShortId](DLWServer *self, SEL a2)
{
  NSString *v3; // x21
  const char *v4; // x20
  size_t v5; // x0
  unsigned __int64 v6; // x21
  __int64 v7; // x2
  __int64 v8; // x22
  __int64 v9; // x23
  __darwin_ct_rune_t v10; // w0
  __int64 v11; // x8
  __int64 v12; // x8
  NSNumber *v13; // x0
  NSNumber *raw_short_id; // x8

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer shortId](self, "shortId"));
  v4 = -[NSString UTF8String](objc_retainAutorelease(v3), "UTF8String");
  objc_release(v3);
  v5 = strlen(v4);
  if ( !v5 )
  {
LABEL_15:
    v7 = 0;
    goto LABEL_16;
  }
  v6 = v5;
  v7 = 0;
  if ( v5 <= 0x10 && (v5 & 1) == 0 )
  {
    v8 = 0;
    v9 = 0;
    while ( 1 )
    {
      v10 = v4[v9];
      if ( v10 < 0 || (_DefaultRuneLocale.__runetype[v10] & 0x10000) == 0 )
        goto LABEL_15;
      v11 = (unsigned int)(v10 - 48);
      if ( (unsigned int)v11 > 9 )
        v11 = __toupper(v10) - 55;
      v8 = v11 | (16 * v8);
      if ( v6 == ++v9 )
      {
        v12 = v8 << (-4 * (unsigned __int8)v6);
        if ( !v8 )
          v12 = 0;
        if ( v6 <= 0xF )
          v7 = v12;
        else
          v7 = v8;
        break;
      }
    }
  }
LABEL_16:
  v13 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedLongLong:](&OBJC_CLASS___NSNumber, "numberWithUnsignedLongLong:", v7));
  raw_short_id = self->_raw_short_id;
  self->_raw_short_id = v13;
  objc_release(raw_short_id);
  return objc_retainAutoreleaseReturnValue(self->_raw_short_id);
}
