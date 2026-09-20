// -[DLWLuaBackend backendWriteData:] @ 0x1001449c4 size=0x104
id __cdecl -[DLWLuaBackend backendWriteData:](DLWLuaBackend *self, SEL a2, id a3)
{
  id v4; // x20
  DLWServer *v5; // x21
  os_unfair_lock_s **v6; // x22
  os_unfair_lock_s *v7; // x21
  id v8; // x22
  void *v9; // x0
  id v10; // x19
  int v12; // [xsp+Ch] [xbp-24h] BYREF

  v4 = objc_retain(a3);
  if ( (-[DLWBackend flags](self, "flags") & 2) != 0 )
    goto LABEL_7;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v6 = -[DLWServer settings](v5, "settings");
  objc_release(v5);
  v7 = *v6;
  os_unfair_lock_lock(*v6 + 2);
  if ( (-[DLWLuaBackend backendSupportsWithContext:](self, "backendSupportsWithContext:", v7) & 2) != 0 )
  {
    os_unfair_lock_unlock(v7 + 2);
LABEL_7:
    v9 = v4;
    goto LABEL_8;
  }
  v12 = 0;
  v8 = objc_retainAutoreleasedReturnValue(
         -[DLWLuaBackend backendExecuteMethod:context:data:code:](
           self,
           "backendExecuteMethod:context:data:code:",
           "wa_lua_on_write_cb",
           v7,
           v4,
           &v12));
  objc_release(v4);
  os_unfair_lock_unlock(v7 + 2);
  if ( v12 == 4 )
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 2);
  v9 = v8;
LABEL_8:
  v10 = objc_retain(v9);
  objc_release(v10);
  return objc_autoreleaseReturnValue(v10);
}