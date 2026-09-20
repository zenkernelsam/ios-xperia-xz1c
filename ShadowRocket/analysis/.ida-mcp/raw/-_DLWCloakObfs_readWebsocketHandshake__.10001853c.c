// -[DLWCloakObfs readWebsocketHandshake:] @ 0x10001853c size=0x190
bool __cdecl -[DLWCloakObfs readWebsocketHandshake:](DLWCloakObfs *self, SEL a2, id a3)
{
  id v4; // x19
  char *v5; // x21
  char *v6; // x0
  signed __int64 v7; // x22
  __int64 v8; // x23
  bool v9; // zf
  bool v10; // w21
  char *v12; // x21
  NSData *v13; // x21
  int v14; // w22
  int v15; // w8
  size_t v16; // x22
  _BYTE v17[12]; // [xsp+Ch] [xbp-C4h] BYREF
  _BYTE __src[64]; // [xsp+18h] [xbp-B8h] BYREF
  _BYTE v19[64]; // [xsp+58h] [xbp-78h] BYREF

  v4 = objc_retain(a3);
  v5 = (char *)objc_msgSend(objc_retainAutorelease(v4), "bytes");
  v6 = strstr(v5, "\r\n\r\n");
  if ( v6
    && (v7 = v6 - v5, v8 = v6 - v5 + 4, (char *)objc_msgSend(v4, "length") - v8 == (_BYTE *)62)
    && ((v5[v7 + 5] & 0x7F) == 0x3C ? (v9 = (v5[v8] & 0xF) == 2) : (v9 = 0), v9) )
  {
    v12 = (char *)objc_msgSend(v4, "length");
    objc_msgSend(v4, "getBytes:range:", v17, v12 - 60, 12);
    objc_msgSend(v4, "getBytes:range:", v19, v12 - 48, 48);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs sharedSecret](self, "sharedSecret"));
    v14 = sub_100017048(v19, 48, 0, -[NSData bytes](objc_retainAutorelease(v13), "bytes"), v17, 12, __src);
    objc_release(v13);
    v10 = v14 != -1;
    if ( v14 != -1 )
    {
      if ( v14 >= 32 )
        v15 = 32;
      else
        v15 = v14;
      v16 = v15;
      memcpy(self->sessionKey, __src, v15);
      memcpy(self->salsaKey, __src, v16);
    }
  }
  else
  {
    v10 = 0;
  }
  objc_release(v4);
  return v10;
}