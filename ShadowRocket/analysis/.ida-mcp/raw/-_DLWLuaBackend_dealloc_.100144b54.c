// -[DLWLuaBackend dealloc] @ 0x100144b54 size=0x90
void __cdecl -[DLWLuaBackend dealloc](DLWLuaBackend *self, SEL a2)
{
  DLWServer *v3; // x20
  wa_crypto_settings_s *v4; // x21
  os_unfair_lock_s *var0; // x20
  objc_super v6; // [xsp+0h] [xbp-30h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v4 = -[DLWServer settings](v3, "settings");
  objc_release(v3);
  var0 = (os_unfair_lock_s *)v4->var0;
  if ( v4->var0 )
  {
    os_unfair_lock_lock(var0 + 2);
    lua_gc(*(_QWORD *)&var0->_os_unfair_lock_opaque, 5, 0);
    os_unfair_lock_unlock(var0 + 2);
  }
  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWLuaBackend;
  -[DLWLuaBackend dealloc](&v6, "dealloc");
}