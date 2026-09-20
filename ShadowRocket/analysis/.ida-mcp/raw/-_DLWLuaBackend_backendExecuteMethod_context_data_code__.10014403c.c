// -[DLWLuaBackend backendExecuteMethod:context:data:code:] @ 0x10014403c size=0x340
id __cdecl -[DLWLuaBackend backendExecuteMethod:context:data:code:](
        DLWLuaBackend *self,
        SEL a2,
        const char *a3,
        $375967E413F75E5D21D77686379B4599 *a4,
        id a5,
        int *a6)
{
  NSData *v10; // x19
  DLWLogger *v11; // x24
  DLWServer *v12; // x25
  NSString *v13; // x26
  DLWLogger *v14; // x22
  DLWServer *v15; // x21
  NSString *v16; // x23
  NSString *v17; // x0
  NSString *v18; // x24
  NSData *v19; // x0
  NSData *v20; // x20
  const void *v22; // x21
  void *v23; // x22
  const void *v24; // x0
  size_t v25; // x22
  NSData *v26; // x21
  size_t __n; // [xsp+18h] [xbp-58h] BYREF

  v10 = (NSData *)objc_retain(a5);
  if ( byte_100804E10 == 1 )
  {
    v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v12, "uuid"));
    -[DLWLogger log:format:](v11, "log:format:", 3, CFSTR("backend lua <%@> function %s"), v13, a3);
    objc_release(v13);
    objc_release(v12);
    objc_release(v11);
  }
  lua_getglobal(a4->var0, a3);
  if ( (unsigned int)lua_type(a4->var0, 0xFFFFFFFFLL) == 6 )
  {
    lua_pushlightuserdata(a4->var0, self);
    lua_pushlstring(a4->var0, -[NSData bytes](objc_retainAutorelease(v10), "bytes"), -[NSData length](v10, "length"));
    if ( (unsigned int)lua_pcallk(a4->var0, 2, 2, 0, 0, 0) )
    {
      if ( byte_100804E10 == 1 )
      {
        v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v16 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v15, "uuid"));
        -[DLWLogger log:format:](
          v14,
          "log:format:",
          0,
          CFSTR("backend lua <%@> error code: %s"),
          v16,
          lua_tolstring(a4->var0, 0xFFFFFFFFLL, 0));
        v17 = v16;
LABEL_9:
        objc_release(v17);
        objc_release(v15);
        objc_release(v14);
        goto LABEL_10;
      }
      goto LABEL_10;
    }
    *a6 = lua_tointegerx(a4->var0, 4294967294LL, 0);
    __n = 0;
    v22 = (const void *)lua_tolstring(a4->var0, 0xFFFFFFFFLL, &__n);
    lua_settop(a4->var0, 4294967293LL);
    v23 = (void *)__n;
    if ( !__n )
    {
      lua_gc(a4->var0, 5, 0);
      v20 = 0;
      goto LABEL_12;
    }
    if ( v23 == (void *)-[NSData length](v10, "length") )
    {
      v24 = -[NSData bytes](objc_retainAutorelease(v10), "bytes");
      v25 = __n;
      if ( !memcmp(v24, v22, __n) )
      {
        v26 = v10;
LABEL_20:
        lua_gc(a4->var0, 5, 0);
        v19 = v26;
        goto LABEL_11;
      }
    }
    else
    {
      v25 = __n;
    }
    v26 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v22, v25));
    objc_release(v10);
    goto LABEL_20;
  }
  if ( byte_100804E10 == 1 )
  {
    v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v15, "uuid"));
    -[DLWLogger log:format:](v14, "log:format:", 0, CFSTR("backend lua <%@> error: function %s is not found"), v18, a3);
    v17 = v18;
    goto LABEL_9;
  }
LABEL_10:
  lua_settop(a4->var0, 4294967294LL);
  v19 = v10;
LABEL_11:
  v10 = objc_retain(v19);
  v20 = v10;
LABEL_12:
  objc_release(v10);
  return objc_autoreleaseReturnValue(v20);
}