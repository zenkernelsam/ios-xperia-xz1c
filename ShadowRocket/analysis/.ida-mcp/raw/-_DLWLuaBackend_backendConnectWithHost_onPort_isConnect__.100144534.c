// -[DLWLuaBackend backendConnectWithHost:onPort:isConnect:] @ 0x100144534 size=0xfc
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWLuaBackend backendConnectWithHost:onPort:isConnect:](
        DLWLuaBackend *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL8 v5; // x20
  __int64 v6; // x21
  NSUUID *v8; // x20
  NSString *v9; // x21
  DLWServer *v10; // x20
  os_unfair_lock_s **v11; // x21
  os_unfair_lock_s *v12; // x20

  v5 = a5;
  v6 = a4;
  -[DLWBackend setHost:](self, "setHost:", a3);
  -[DLWBackend setPort:](self, "setPort:", v6);
  -[DLWBackend setIsConnect:](self, "setIsConnect:", v5);
  -[DLWBackend setFlags:](self, "setFlags:", 0);
  v8 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
  v9 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v8, "UUIDString"));
  -[DLWLuaBackend setUid:](self, "setUid:", v9);
  objc_release(v9);
  objc_release(v8);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v11 = -[DLWServer settings](v10, "settings");
  objc_release(v10);
  v12 = *v11;
  os_unfair_lock_lock(*v11 + 2);
  LOBYTE(v11) = (unsigned __int8)-[DLWLuaBackend backendSupportsWithContext:](self, "backendSupportsWithContext:", v12);
  os_unfair_lock_unlock(v12 + 2);
  if ( ((unsigned __int8)v11 & 1) != 0 )
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x10);
  return 1;
}