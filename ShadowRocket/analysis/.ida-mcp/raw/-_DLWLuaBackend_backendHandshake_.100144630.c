// -[DLWLuaBackend backendHandshake] @ 0x100144630 size=0x218
bool __cdecl -[DLWLuaBackend backendHandshake](DLWLuaBackend *self, SEL a2)
{
  DLWServer *v3; // x20
  os_unfair_lock_s **v4; // x21
  os_unfair_lock_s *v5; // x22
  int v6; // w8
  __int64 v7; // x0
  DLWLogger *v8; // x20
  DLWServer *v9; // x19
  NSString *v10; // x21
  DLWLogger *v11; // x20
  DLWServer *v12; // x19
  NSString *v13; // x21
  int v15; // w19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v4 = -[DLWServer settings](v3, "settings");
  objc_release(v3);
  v5 = *v4;
  os_unfair_lock_lock(*v4 + 2);
  lua_getglobal(*(_QWORD *)&v5->_os_unfair_lock_opaque, "wa_lua_on_handshake_cb");
  v6 = lua_type(*(_QWORD *)&v5->_os_unfair_lock_opaque, 0xFFFFFFFFLL);
  v7 = *(_QWORD *)&v5->_os_unfair_lock_opaque;
  if ( v6 != 6 )
  {
    lua_settop(v7, 4294967294LL);
    os_unfair_lock_unlock(v5 + 2);
    if ( byte_100804E10 == 1 )
    {
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v12, "uuid"));
      -[DLWLogger log:format:](v11, "log:format:", 0, CFSTR("backend lua <%@> error code: lua_isfunction"), v13);
      objc_release(v13);
      objc_release(v12);
      objc_release(v11);
    }
    return 1;
  }
  lua_pushlightuserdata(v7, self);
  if ( (unsigned int)lua_pcallk(*(_QWORD *)&v5->_os_unfair_lock_opaque, 1, 1, 0, 0, 0) )
  {
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v9, "uuid"));
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        0,
        CFSTR("backend lua <%@> error code: %s"),
        v10,
        lua_tolstring(*(_QWORD *)&v5->_os_unfair_lock_opaque, 0xFFFFFFFFLL, 0));
      objc_release(v10);
      objc_release(v9);
      objc_release(v8);
    }
    lua_settop(*(_QWORD *)&v5->_os_unfair_lock_opaque, 4294967294LL);
    os_unfair_lock_unlock(v5 + 2);
    return 1;
  }
  v15 = lua_toboolean(*(_QWORD *)&v5->_os_unfair_lock_opaque, 0xFFFFFFFFLL);
  lua_settop(*(_QWORD *)&v5->_os_unfair_lock_opaque, 4294967294LL);
  os_unfair_lock_unlock(v5 + 2);
  return v15 != 0;
}