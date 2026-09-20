// -[DLWServer maybeSupportsHTTP2] @ 0x100068758
bool __cdecl -[DLWServer maybeSupportsHTTP2](DLWServer *self, SEL a2)
{
  int v2; // w8
  NSString *v4; // x20
  NSString *v5; // x21
  char v6; // w8
  unsigned int v7; // w20
  NSString *v9; // x22
  unsigned __int8 v10; // w23
  unsigned __int8 v11; // w0
  char v12; // [xsp+Fh] [xbp-31h] BYREF

  v2 = *(_DWORD *)&self->support >> 30;
  if ( v2 )
  {
    v6 = v2 == 2;
    return v6 & 1;
  }
  if ( -[DLWServer supportsHTTP2](self, "supportsHTTP2") || !-[DLWServer h2](self, "h2") )
    goto LABEL_8;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  if ( (unsigned int)objc_msgSend(CFSTR("websocket"), "isEqualToString:", v4) )
    goto LABEL_7;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  if ( (unsigned int)objc_msgSend(CFSTR("ws"), "isEqualToString:", v5) )
  {
    objc_release(v5);
LABEL_7:
    objc_release(v4);
    goto LABEL_8;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  v10 = (unsigned __int8)objc_msgSend(CFSTR("wss"), "isEqualToString:", v9);
  objc_release(v9);
  objc_release(v5);
  objc_release(v4);
  if ( (v10 & 1) == 0 )
  {
    v7 = 0x40000000;
    if ( -[DLWServer supportsBackendTLS](self, "supportsBackendTLS") )
    {
      v12 = 0;
      v11 = -[DLWServer supportsWebsocketTLS:](self, "supportsWebsocketTLS:", &v12);
      v6 = v11 ^ 1;
      if ( (v11 & 1) != 0 )
        v7 = 0x40000000;
      else
        v7 = 0x80000000;
    }
    else
    {
      v6 = 0;
    }
    goto LABEL_9;
  }
LABEL_8:
  v6 = 0;
  v7 = 0x40000000;
LABEL_9:
  *(_DWORD *)&self->support = *(_DWORD *)&self->support & 0x3FFFFFFF | v7;
  return v6 & 1;
}
