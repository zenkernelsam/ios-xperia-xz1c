// -[DLWCloakObfs readTLSHandshake:] @ 0x100017ad4
bool __cdecl -[DLWCloakObfs readTLSHandshake:](DLWCloakObfs *self, SEL a2, id a3)
{
  id v4; // x19
  NSData *v5; // x22
  int v6; // w21
  int v7; // w8
  size_t v8; // x21
  bool v9; // w20
  _BYTE __src[64]; // [xsp+8h] [xbp-B8h] BYREF
  _BYTE v12[12]; // [xsp+48h] [xbp-78h] BYREF
  int v13; // [xsp+54h] [xbp-6Ch] BYREF
  __int64 v14; // [xsp+68h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  if ( (unsigned __int64)objc_msgSend(v4, "length") < 0x79
    || (objc_msgSend(v4, "getBytes:range:", v12, 11, 32),
        objc_msgSend(v4, "getBytes:range:", &v14, 89, 32),
        v5 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs sharedSecret](self, "sharedSecret")),
        v6 = sub_100017048(&v13, 48, 0, -[NSData bytes](objc_retainAutorelease(v5), "bytes"), v12, 12, __src),
        objc_release(v5),
        v6 == -1) )
  {
    v9 = 0;
  }
  else
  {
    if ( v6 >= 32 )
      v7 = 32;
    else
      v7 = v6;
    v8 = v7;
    memcpy(self->sessionKey, __src, v7);
    memcpy(self->salsaKey, __src, v8);
    v9 = 1;
  }
  objc_release(v4);
  return v9;
}
