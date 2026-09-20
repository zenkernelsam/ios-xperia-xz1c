// -[DLWRelay readAddressWithBuffer:host:port:] @ 0x100051710
signed __int64 __cdecl -[DLWRelay readAddressWithBuffer:host:port:](
        DLWRelay *self,
        SEL a2,
        wa_buf_s *a3,
        id *a4,
        unsigned __int16 *a5)
{
  char *var4; // x8
  unsigned __int64 var2; // x9
  int v10; // w10
  unsigned int v11; // w8
  __int64 v12; // x23
  char v14[46]; // [xsp+1Ah] [xbp-66h] BYREF

  if ( a4 )
    *a4 = 0;
  if ( a5 )
    *a5 = 0;
  if ( !a3 )
    return -1;
  var4 = a3->var4;
  if ( !var4 )
    goto LABEL_23;
  var2 = a3->var2;
  if ( !var2 )
    goto LABEL_23;
  v10 = (unsigned __int8)*var4;
  if ( v10 == 4 )
  {
    if ( var2 > 0x12 )
    {
      if ( a4 )
      {
        inet_ntop(30, var4 + 1, v14, 0x2Eu);
        *a4 = objc_autorelease(objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v14)));
      }
      if ( !a5 )
        goto LABEL_30;
      v11 = bswap32(*(unsigned __int16 *)(a3->var4 + 17)) >> 16;
      goto LABEL_29;
    }
    goto LABEL_23;
  }
  if ( v10 == 3 )
  {
    if ( var2 != 1 )
    {
      v12 = (unsigned __int8)var4[1];
      if ( var2 >= v12 + 4 )
      {
        if ( a4 )
          *a4 = objc_autorelease(
                  objc_retainAutoreleasedReturnValue(
                    +[NSString stringWithFormat:](
                      &OBJC_CLASS___NSString,
                      "stringWithFormat:",
                      CFSTR("%.*s"),
                      v12,
                      var4 + 2)));
        if ( !a5 )
          goto LABEL_30;
        v11 = bswap32(*(unsigned __int16 *)&a3->var4[v12 + 2]) >> 16;
        goto LABEL_29;
      }
    }
    goto LABEL_23;
  }
  if ( v10 != 1 || var2 <= 6 )
  {
LABEL_23:
    a3->var2 = 0;
    return -1;
  }
  if ( a4 )
  {
    inet_ntop(2, var4 + 1, v14, 0x10u);
    *a4 = objc_autorelease(objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v14)));
  }
  if ( !a5 )
    goto LABEL_30;
  v11 = bswap32(*(unsigned __int16 *)(a3->var4 + 5)) >> 16;
LABEL_29:
  *a5 = v11;
LABEL_30:
  sub_1000C189C(a3, 0);
  return a3->var2;
}
