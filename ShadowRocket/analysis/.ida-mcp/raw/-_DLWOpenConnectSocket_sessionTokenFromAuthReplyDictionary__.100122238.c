// -[DLWOpenConnectSocket sessionTokenFromAuthReplyDictionary:] @ 0x100122238 size=0xe8
id __cdecl -[DLWOpenConnectSocket sessionTokenFromAuthReplyDictionary:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  void *v4; // x21
  void *v5; // x19
  __int64 v6; // x0
  void *v7; // x20
  NSMutableDictionary *v8; // x21
  id v9; // x0

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "objectForKeyedSubscript:", CFSTR("config-auth")));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("session-token")));
  objc_release(v4);
  v6 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(v5, v6) & 1) != 0 )
  {
    v7 = v5;
  }
  else
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket authCookies](self, "authCookies"));
    v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v8, "objectForKeyedSubscript:", CFSTR("webvpn")));
    objc_release(v5);
    objc_release(v8);
    if ( objc_msgSend(v7, "length") )
      v5 = v7;
    else
      v5 = 0;
  }
  v9 = objc_retainAutoreleaseReturnValue(v5);
  objc_release(v7);
  return v5;
}