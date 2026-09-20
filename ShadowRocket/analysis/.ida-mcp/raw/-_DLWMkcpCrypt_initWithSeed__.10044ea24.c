// -[DLWMkcpCrypt initWithSeed:] @ 0x10044ea24
DLWMkcpCrypt *__cdecl -[DLWMkcpCrypt initWithSeed:](DLWMkcpCrypt *self, SEL a2, id a3)
{
  id v4; // x19
  DLWMkcpCrypt *v5; // x20
  const char *v6; // x21
  size_t v7; // x0
  __int64 v8; // x0
  __int64 v9; // x21
  __int64 v10; // x0
  __int64 v11; // x0
  __int64 v12; // x21
  __int64 v13; // x0
  objc_super v15; // [xsp+8h] [xbp-58h] BYREF
  _BYTE v16[32]; // [xsp+18h] [xbp-48h] BYREF

  v4 = objc_retain(a3);
  v15.receiver = self;
  v15.super_class = (Class)&OBJC_CLASS___DLWMkcpCrypt;
  v5 = -[DLWMkcpCrypt init](&v15, "init");
  if ( v5 && objc_msgSend(v4, "length") )
  {
    v6 = (const char *)objc_msgSend(objc_retainAutorelease(v4), "UTF8String");
    v7 = strlen(v6);
    v8 = sub_1002EA1FC(v6, v7, v16);
    v16[16] = 0;
    v9 = sub_100265F9C(v8);
    v5->enc = (evp_cipher_ctx_st *)v9;
    v10 = sub_10026783C();
    sub_1002666DC(v9, v10, 0, v16, 0);
    v11 = sub_10026651C(v5->enc, 9, 12, 0);
    v12 = sub_100265F9C(v11);
    v5->dec = (evp_cipher_ctx_st *)v12;
    v13 = sub_10026783C();
    sub_100266724(v12, v13, 0, v16, 0);
    sub_10026651C(v5->dec, 9, 12, 0);
  }
  objc_release(v4);
  return v5;
}
