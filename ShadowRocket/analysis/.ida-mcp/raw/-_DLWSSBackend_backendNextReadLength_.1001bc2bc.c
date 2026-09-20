// -[DLWSSBackend backendNextReadLength] @ 0x1001bc2bc size=0xdc
unsigned __int64 __cdecl -[DLWSSBackend backendNextReadLength](DLWSSBackend *self, SEL a2)
{
  unsigned __int8 v3; // w20
  unsigned __int8 v4; // w0
  DLWServer *v5; // x20
  unsigned __int8 v6; // w21
  DLWWSBackend *v8; // x19
  unsigned __int64 v9; // x20

  if ( (-[DLWBackend flags](self, "flags") & 0x20) != 0 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWSSBackend backend](self, "backend"));
    v9 = -[DLWWSBackend websocketNextReadLength](v8, "websocketNextReadLength");
    objc_release(v8);
    return v9;
  }
  v3 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  v4 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  if ( (v3 & 4) != 0 )
  {
    if ( (v4 & 1) != 0 )
      return sub_10017B9A8(self->decryptor);
    return 0;
  }
  if ( (v4 & 8) == 0 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v6 = -[DLWServer isSingleQuic](v5, "isSingleQuic");
    objc_release(v5);
    if ( (v6 & 1) == 0 )
      return sub_10017B9A8(self->decryptor);
    return 0;
  }
  return sub_10014E5BC(self->tls);
}