// -[NSMutableData appendSetCookieString:] @ 0x10003920c
void __cdecl -[NSMutableData appendSetCookieString:](NSMutableData *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x24
  char *v6; // x22
  char *v7; // x0
  char *v8; // x23
  char *v9; // x26
  unsigned __int64 v10; // x20
  char *v11; // x27
  char *v12; // x28
  char *v13; // x8
  unsigned __int64 v14; // x21
  int v15; // w9
  __int64 v16; // x19
  char *v17; // x22
  __int64 v18; // x24
  bool v19; // zf
  bool v20; // cc
  char *v21; // x23
  void *v22; // [xsp+0h] [xbp-70h]
  id v23; // [xsp+8h] [xbp-68h]
  char *v24; // [xsp+10h] [xbp-60h]
  NSMutableData *v25; // [xsp+18h] [xbp-58h]

  v4 = objc_retain(a3);
  if ( !objc_msgSend(v4, "length") )
    goto LABEL_36;
  v25 = self;
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "dataUsingEncoding:", 4));
  v6 = (char *)objc_msgSend(objc_retainAutorelease(v5), "bytes");
  v7 = (char *)objc_msgSend(v5, "length");
  v8 = v7;
  if ( !v7 )
  {
    v14 = 0;
    goto LABEL_32;
  }
  v9 = 0;
  v10 = 0;
  v11 = v7 - 1;
  v12 = v6 + 1;
  do
  {
    if ( v9[(_QWORD)v6] != 44 )
    {
      v14 = v10;
      goto LABEL_26;
    }
    v13 = v9;
    do
    {
      if ( v11 == v13 )
      {
        v14 = v10;
        goto LABEL_32;
      }
      v14 = (unsigned __int64)(v13 + 1);
      v15 = (unsigned __int8)(v13++)[(_QWORD)v12];
    }
    while ( v15 == 32 );
    v22 = v5;
    v23 = v4;
    v16 = 0;
    v24 = v6;
    v17 = &v6[v14];
    while ( 1 )
    {
      v18 = v17[v16];
      if ( v18 < 0 )
        break;
      if ( (_DefaultRuneLocale.__runetype[v18] & 0x500) == 0 )
        goto LABEL_13;
LABEL_17:
      ++v16;
      if ( v14 + v16 >= (unsigned __int64)v8 )
        goto LABEL_25;
    }
    if ( __maskrune((unsigned __int8)v17[v16], 0x500u) )
      goto LABEL_17;
LABEL_13:
    v19 = (unsigned int)(unsigned __int8)v18 - 33 > 0x3F
       || ((1LL << ((unsigned __int8)v18 - 33)) & 0xE00000000000367DLL) == 0;
    if ( !v19 || (unsigned __int8)v18 == 126 || (unsigned __int8)v18 == 124 )
      goto LABEL_17;
    if ( !v16 )
    {
LABEL_25:
      v14 = v10;
      v5 = v22;
      v4 = v23;
      v6 = v24;
      goto LABEL_26;
    }
    v6 = v24;
    v5 = v22;
    if ( v24[v14 + v16] == 61 )
    {
      -[NSMutableData appendBytes:length:](v25, "appendBytes:length:", "Set-Cookie: ", 12);
      -[NSMutableData appendBytes:length:](v25, "appendBytes:length:", &v24[v10], &v9[-v10]);
      -[NSMutableData appendBytes:length:](v25, "appendBytes:length:", "\r\n", 2);
      v6 = v24;
    }
    else
    {
      v14 = v10;
    }
    v4 = v23;
LABEL_26:
    ++v9;
    v10 = v14;
  }
  while ( v9 != v8 );
LABEL_32:
  v20 = (unsigned __int64)v8 > v14;
  v21 = &v8[-v14];
  if ( v20 )
  {
    -[NSMutableData appendBytes:length:](v25, "appendBytes:length:", "Set-Cookie: ", 12);
    -[NSMutableData appendBytes:length:](v25, "appendBytes:length:", &v6[v14], v21);
    -[NSMutableData appendBytes:length:](v25, "appendBytes:length:", "\r\n", 2);
  }
  objc_release(v5);
LABEL_36:
  objc_release(v4);
}
