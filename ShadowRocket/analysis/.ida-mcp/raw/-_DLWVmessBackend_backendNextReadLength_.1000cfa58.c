// -[DLWVmessBackend backendNextReadLength] @ 0x1000cfa58 size=0x11c
unsigned __int64 __cdecl -[DLWVmessBackend backendNextReadLength](DLWVmessBackend *self, SEL a2)
{
  $BA7A08443E6A9D080E6E3C303634271E *decryptor; // x8
  DLWServer *v4; // x20
  NSString *v5; // x21
  unsigned __int8 v6; // w22
  DLWWSBackend *v8; // x19
  unsigned __int64 v9; // x20
  $BA7A08443E6A9D080E6E3C303634271E *v10; // x8
  unsigned __int64 var13; // x9

  if ( (-[DLWBackend flags](self, "flags") & 0x400) != 0 )
    return 0;
  if ( (-[DLWBackend flags](self, "flags") & 0x20) != 0 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backend](self, "backend"));
    v9 = -[DLWWSBackend websocketNextReadLength](v8, "websocketNextReadLength");
    objc_release(v8);
    return v9;
  }
  else
  {
    if ( (-[DLWBackend flags](self, "flags") & 0x40) != 0 )
      return 0;
    if ( (-[DLWBackend flags](self, "flags") & 1) == 0 )
      return 0;
    decryptor = self->decryptor;
    if ( decryptor )
    {
      if ( *((_BYTE *)decryptor->var1 + 112) == 2 )
        return 0;
    }
    if ( -[DLWBackend isDatagram](self, "isDatagram") )
      return 0;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v4, "obfs"));
    v6 = -[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("quic"));
    objc_release(v5);
    objc_release(v4);
    if ( (v6 & 1) != 0 )
      return 0;
    v10 = self->decryptor;
    var13 = v10->var13;
    if ( var13 )
      return var13 - v10->var14.var2;
    else
      return 2;
  }
}