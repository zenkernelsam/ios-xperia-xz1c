// -[DLWHysteriaSession obfsBytes:length:encoded:] @ 0x1001a2488 size=0x19c
void __cdecl -[DLWHysteriaSession obfsBytes:length:encoded:](
        DLWHysteriaSession *self,
        SEL a2,
        char *a3,
        unsigned __int64 a4,
        bool a5)
{
  size_t v5; // x20
  unsigned __int64 v6; // x25
  DLWServer *v9; // x23
  NSString *v10; // x24
  const char *v11; // x22
  size_t v12; // x23
  int v13; // w8
  char *v14; // x9
  CC_SHA256_CTX c; // [xsp+8h] [xbp-148h] BYREF
  unsigned __int8 md[32]; // [xsp+D8h] [xbp-78h] BYREF

  if ( (self->flags & 0x400) != 0 )
    v5 = 8;
  else
    v5 = 16;
  v6 = a4 - v5;
  if ( a4 > v5 )
  {
    if ( a5 )
      arc4random_buf(a3, v5);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWServer obfsParam](v9, "obfsParam"));
    v11 = -[NSString UTF8String](objc_retainAutorelease(v10), "UTF8String");
    objc_release(v10);
    objc_release(v9);
    v12 = strlen(v11);
    if ( (self->flags & 0x400) != 0 )
    {
      sub_1002A4BCC(&c);
      sub_1002A4C24(&c, v11, v12);
      sub_1002A4C24(&c, a3, v5);
      sub_1002A524C(md, &c);
    }
    else
    {
      CC_SHA256_Init(&c);
      CC_SHA256_Update(&c, v11, v12);
      CC_SHA256_Update(&c, a3, v5);
      CC_SHA256_Final(md, &c);
    }
    v13 = 0;
    v14 = &a3[v5];
    do
    {
      *v14++ ^= md[v13++ & 0x1F];
      --v6;
    }
    while ( v6 );
  }
}