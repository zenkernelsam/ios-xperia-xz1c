// -[DLWOpenConnectSocket applyAuthInitDictionary:] @ 0x100121fe8
void __cdecl -[DLWOpenConnectSocket applyAuthInitDictionary:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  void *v4; // x19
  void *v5; // x21
  __int64 v6; // x0
  void *v7; // x22
  __int64 v8; // x0
  char isKindOfClass; // w23
  void *v10; // x22
  void *v11; // x22
  __int64 v12; // x0
  char v13; // w23
  void *v14; // x22
  void *v15; // x22
  __int64 v16; // x0
  char v17; // w23
  void *v18; // x22
  void *v19; // x22
  __int64 v20; // x0
  char v21; // w23
  void *v22; // x22

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "objectForKeyedSubscript:", CFSTR("config-auth")));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("opaque")));
  v6 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(v5, v6) & 1) != 0 )
  {
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectForKeyedSubscript:", CFSTR("tunnel-group")));
    v8 = objc_opt_class(&OBJC_CLASS___NSString);
    isKindOfClass = objc_opt_isKindOfClass(v7, v8);
    objc_release(v7);
    if ( (isKindOfClass & 1) != 0 )
    {
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectForKeyedSubscript:", CFSTR("tunnel-group")));
      -[DLWOpenConnectSocket setTunnelGroup:](self, "setTunnelGroup:", v10);
      objc_release(v10);
    }
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectForKeyedSubscript:", CFSTR("group-alias")));
    v12 = objc_opt_class(&OBJC_CLASS___NSString);
    v13 = objc_opt_isKindOfClass(v11, v12);
    objc_release(v11);
    if ( (v13 & 1) != 0 )
    {
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectForKeyedSubscript:", CFSTR("group-alias")));
      -[DLWOpenConnectSocket setGroupAlias:](self, "setGroupAlias:", v14);
      objc_release(v14);
    }
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectForKeyedSubscript:", CFSTR("config-hash")));
    v16 = objc_opt_class(&OBJC_CLASS___NSString);
    v17 = objc_opt_isKindOfClass(v15, v16);
    objc_release(v15);
    if ( (v17 & 1) != 0 )
    {
      v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectForKeyedSubscript:", CFSTR("config-hash")));
      -[DLWOpenConnectSocket setConfigHash:](self, "setConfigHash:", v18);
      objc_release(v18);
    }
  }
  v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("tunnel-group")));
  v20 = objc_opt_class(&OBJC_CLASS___NSString);
  v21 = objc_opt_isKindOfClass(v19, v20);
  objc_release(v19);
  if ( (v21 & 1) != 0 )
  {
    v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("tunnel-group")));
    -[DLWOpenConnectSocket setTunnelGroup:](self, "setTunnelGroup:", v22);
    objc_release(v22);
  }
  objc_release(v5);
  objc_release(v4);
}
