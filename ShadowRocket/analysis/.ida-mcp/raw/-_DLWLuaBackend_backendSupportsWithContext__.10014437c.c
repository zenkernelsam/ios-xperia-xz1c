// -[DLWLuaBackend backendSupportsWithContext:] @ 0x10014437c size=0x19c
unsigned int __cdecl -[DLWLuaBackend backendSupportsWithContext:](
        DLWLuaBackend *self,
        SEL a2,
        $375967E413F75E5D21D77686379B4599 *a3)
{
  DLWLogger *v5; // x21
  DLWServer *v6; // x20
  NSString *v7; // x22
  unsigned int v8; // w20
  __int64 v10; // [xsp+8h] [xbp-28h]

  lua_getglobal(a3->var0, "wa_lua_on_flags_cb");
  if ( (unsigned int)lua_type(a3->var0, 0xFFFFFFFFLL) == 6 )
  {
    lua_pushlightuserdata(a3->var0, self);
    if ( !(unsigned int)lua_pcallk(a3->var0, 1, 1, 0, 0, 0) )
    {
      v8 = lua_tointegerx(a3->var0, 0xFFFFFFFFLL, 0);
      goto LABEL_9;
    }
    if ( byte_100804E10 == 1 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v6, "uuid"));
      -[DLWLogger log:format:](
        v5,
        "log:format:",
        0,
        CFSTR("backend lua <%@> error code: %s"),
        v7,
        lua_tolstring(a3->var0, 0xFFFFFFFFLL, 0));
LABEL_7:
      objc_release(v7);
      objc_release(v6);
      objc_release(v5);
    }
  }
  else if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v6, "uuid"));
    -[DLWLogger log:format:](
      v5,
      "log:format:",
      0,
      CFSTR("backend lua <%@> error: function wa_lua_on_flags_cb is not found"),
      v7,
      v10);
    goto LABEL_7;
  }
  v8 = 0;
LABEL_9:
  lua_settop(a3->var0, 4294967294LL);
  return v8;
}