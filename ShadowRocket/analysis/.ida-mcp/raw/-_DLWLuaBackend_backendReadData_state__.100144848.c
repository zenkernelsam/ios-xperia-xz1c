// -[DLWLuaBackend backendReadData:state:] @ 0x100144848 size=0x17c
id __cdecl -[DLWLuaBackend backendReadData:state:](DLWLuaBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  id v6; // x21
  DLWServer *v7; // x22
  wa_crypto_settings_s *v8; // x23
  os_unfair_lock_s *var0; // x23
  id v10; // x22
  signed __int64 v11; // x8
  void *v12; // x0
  id v13; // x19
  int v15; // [xsp+Ch] [xbp-34h] BYREF

  v6 = objc_retain(a3);
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 1);
  if ( (-[DLWBackend flags](self, "flags") & 4) == 0 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v8 = -[DLWServer settings](v7, "settings");
    objc_release(v7);
    var0 = (os_unfair_lock_s *)v8->var0;
    os_unfair_lock_lock(var0 + 2);
    if ( (-[DLWLuaBackend backendSupportsWithContext:](self, "backendSupportsWithContext:", var0) & 4) == 0 )
    {
      v15 = 0;
      v10 = objc_retainAutoreleasedReturnValue(
              -[DLWLuaBackend backendExecuteMethod:context:data:code:](
                self,
                "backendExecuteMethod:context:data:code:",
                "wa_lua_on_read_cb",
                var0,
                v6,
                &v15));
      objc_release(v6);
      os_unfair_lock_unlock(var0 + 2);
      if ( v15 > 1 )
      {
        if ( v15 != 2 )
        {
          if ( v15 != 3 )
          {
            if ( v15 == 4 )
            {
              *a4 = 0;
              -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 4);
            }
            goto LABEL_18;
          }
          v11 = 4;
          goto LABEL_17;
        }
      }
      else if ( v15 != -1 )
      {
        if ( v15 )
        {
          if ( v15 == 1 )
          {
            v11 = 1;
LABEL_17:
            *a4 = v11;
          }
        }
        else
        {
          *a4 = 0;
        }
LABEL_18:
        v12 = v10;
        goto LABEL_19;
      }
      v11 = 2;
      goto LABEL_17;
    }
    os_unfair_lock_unlock(var0 + 2);
  }
  *a4 = 0;
  v12 = v6;
LABEL_19:
  v13 = objc_retain(v12);
  objc_release(v13);
  return objc_autoreleaseReturnValue(v13);
}