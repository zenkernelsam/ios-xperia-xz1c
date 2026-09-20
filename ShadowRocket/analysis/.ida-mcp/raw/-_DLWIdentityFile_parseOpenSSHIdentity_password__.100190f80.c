// -[DLWIdentityFile parseOpenSSHIdentity:password:] @ 0x100190f80
bool __cdecl -[DLWIdentityFile parseOpenSSHIdentity:password:](DLWIdentityFile *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  _BYTE *v8; // x0
  __int64 v9; // x1
  _BYTE *v10; // x21
  __int64 v11; // x23
  char *v12; // x0
  bool v13; // w22
  void *v14; // x23
  NSCharacterSet *v15; // x24
  void *v16; // x21
  void *v17; // x0
  void *v18; // x23
  char *v19; // x24
  char *v20; // x24
  char *v21; // x25
  const char *v22; // x24
  __int64 v23; // x26
  char *v24; // x25
  char *v25; // x26
  const char *v26; // x25
  __int64 v27; // x27
  unsigned __int64 v28; // x26
  unsigned __int64 v29; // x27
  NSString *v30; // x0
  NSString *typeName; // x8
  unsigned int v33; // [xsp+1Ch] [xbp-54h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_msgSend(v6, "rangeOfString:", CFSTR("-----BEGIN OPENSSH PRIVATE KEY-----"));
  if ( v8 == (_BYTE *)0x7FFFFFFFFFFFFFFFLL
    || (v10 = v8,
        v11 = v9,
        v12 = (char *)objc_msgSend(v6, "rangeOfString:", CFSTR("-----END OPENSSH PRIVATE KEY-----")),
        v12 == (char *)0x7FFFFFFFFFFFFFFFLL) )
  {
    v13 = 0;
  }
  else
  {
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "substringWithRange:", &v10[v11], v12 - &v10[v11]));
    v15 = objc_retainAutoreleasedReturnValue(+[NSCharacterSet newlineCharacterSet](&OBJC_CLASS___NSCharacterSet, "newlineCharacterSet"));
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "stringByTrimmingCharactersInSet:", v15));
    objc_release(v14);
    objc_release(v15);
    v17 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSData), "initWithBase64EncodedString:options:", v16, 1);
    v18 = v17;
    if ( !v17 )
      goto LABEL_19;
    v19 = (char *)objc_msgSend(v17, "length");
    if ( v19 < (char *)objc_msgSend(CFSTR("openssh-key-v1"), "length") + 1 )
      goto LABEL_19;
    if ( memcmp(
           objc_msgSend(objc_retainAutorelease(v18), "bytes"),
           objc_msgSend(CFSTR("openssh-key-v1"), "UTF8String"),
           (size_t)objc_msgSend(CFSTR("openssh-key-v1"), "length")) )
    {
      goto LABEL_19;
    }
    v20 = (char *)objc_msgSend(CFSTR("openssh-key-v1"), "length");
    v33 = 0;
    if ( !(unsigned int)objc_msgSend(v18, "getU32:range:", &v33, v20 + 1, 4) )
      goto LABEL_19;
    v21 = v20 + 5;
    v22 = &v20[(_QWORD)objc_msgSend(objc_retainAutorelease(v18), "bytes") + 5];
    v23 = v33;
    if ( !objc_msgSend(v7, "length") )
    {
      if ( strcmp(v22, "none") )
        goto LABEL_19;
    }
    if ( (v24 = &v21[v23], (unsigned int)objc_msgSend(v18, "getU32:range:", &v33, v24, 4))
      && ((v25 = v24 + 4,
           v26 = &v24[(_QWORD)objc_msgSend(objc_retainAutorelease(v18), "bytes") + 4],
           v27 = v33,
           !strcmp(v26, "none"))
       || !strcmp(v26, "bcrypt"))
      && (v28 = (unsigned __int64)&v25[v27], v28 <= (unsigned __int64)objc_msgSend(v18, "length"))
      && (unsigned int)objc_msgSend(v18, "getU32:range:", &v33, v28, 4)
      && (v29 = v28 + v33, v29 + 8 <= (unsigned __int64)objc_msgSend(v18, "length"))
      && (unsigned int)objc_msgSend(v18, "getU32:range:", &v33, v29 + 4, 4)
      && v29 + 8 <= (unsigned __int64)objc_msgSend(v18, "length") )
    {
      v30 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("cipher:%s kdf:%s"),
                v22,
                v26));
      typeName = self->_typeName;
      self->_typeName = v30;
      objc_release(typeName);
      v13 = 1;
    }
    else
    {
LABEL_19:
      v13 = 0;
    }
    objc_release(v18);
    objc_release(v16);
  }
  objc_release(v7);
  objc_release(v6);
  return v13;
}
