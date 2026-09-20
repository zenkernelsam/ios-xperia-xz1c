// -[DLWBearerToken getPolicy:skipScripting:fromValue:] @ 0x1001b1bb8
bool __cdecl -[DLWBearerToken getPolicy:skipScripting:fromValue:](
        DLWBearerToken *self,
        SEL a2,
        id *a3,
        bool *a4,
        id a5)
{
  id v8; // x21
  void *v9; // x19
  bool v10; // w20
  void *v11; // x0
  void *v12; // x21
  _QWORD *v13; // x26
  _BYTE *v14; // x24
  char *v15; // x0
  char *v16; // x25
  unsigned __int64 v17; // x28
  __int64 v18; // x0
  bool v19; // zf
  _QWORD v22[2]; // [xsp+4h] [xbp-6Ch] BYREF
  int v23; // [xsp+14h] [xbp-5Ch]

  v8 = objc_retain(a5);
  if ( (unsigned int)objc_msgSend(v8, "hasPrefix:", CFSTR("Bearer ")) )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "substringFromIndex:", 7));
    objc_release(v8);
    if ( (unsigned __int64)objc_msgSend(v9, "length") >= 0x15 )
    {
      v11 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSData), "initWithBase64EncodedString:options:", v9, 0);
      v12 = v11;
      if ( !v11 )
        goto LABEL_15;
      if ( (unsigned __int64)objc_msgSend(v11, "length") < 0x15 )
        goto LABEL_15;
      v13 = objc_msgSend(objc_retainAutorelease(v12), "bytes");
      v14 = objc_msgSend(objc_retainAutorelease(v12), "bytes");
      v15 = (char *)objc_msgSend(v12, "length");
      if ( (v14[20] & 0xFE) != 0x30 )
        goto LABEL_15;
      v16 = v15;
      v17 = (unsigned __int64)(v15 - 20);
      v18 = sub_1002686EC();
      sub_100271474(v18, self->_signKey, 20, v14 + 20, v17, v22, 0);
      v19 = v22[0] == *v13 && v22[1] == v13[1];
      if ( v19 && v23 == (unsigned __int64)*((unsigned int *)v13 + 4) )
      {
        *a4 = v14[20] == 49;
        *a3 = 0;
        if ( v17 >= 2 )
          *a3 = objc_autorelease(
                  objc_msgSend(
                    objc_alloc((Class)&OBJC_CLASS___NSString),
                    "initWithBytes:length:encoding:",
                    v14 + 21,
                    v16 - 21,
                    4));
        v10 = 1;
      }
      else
      {
LABEL_15:
        v10 = 0;
      }
      objc_release(v12);
    }
    else
    {
      v10 = 0;
    }
  }
  else
  {
    v10 = 0;
    v9 = v8;
  }
  objc_release(v9);
  return v10;
}
