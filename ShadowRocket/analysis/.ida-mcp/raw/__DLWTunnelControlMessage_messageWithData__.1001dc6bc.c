// +[DLWTunnelControlMessage messageWithData:] @ 0x1001dc6bc size=0x180
id __cdecl +[DLWTunnelControlMessage messageWithData:](id a1, SEL a2, id a3)
{
  void *v4; // x19
  id v5; // x20
  __int64 v6; // x0
  id v7; // x24
  id v8; // x21
  void *v9; // x23
  __int64 v10; // x0
  void *v11; // x24
  void *v12; // x22
  void *v13; // x25

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "dlw_decryptedNetworkData"));
  if ( objc_msgSend(v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(
           +[NSJSONSerialization JSONObjectWithData:options:error:](
             &OBJC_CLASS___NSJSONSerialization,
             "JSONObjectWithData:options:error:",
             v4,
             0,
             0));
    v6 = objc_opt_class(&OBJC_CLASS___NSDictionary);
    v7 = 0;
    if ( (objc_opt_isKindOfClass(v5, v6) & 1) == 0 )
    {
LABEL_12:
      objc_release(v5);
      goto LABEL_13;
    }
    v8 = objc_retain(v5);
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("version")));
    v10 = objc_opt_class(&OBJC_CLASS___NSNumber);
    if ( (objc_opt_isKindOfClass(v9, v10) & 1) != 0 && objc_msgSend(v9, "integerValue") == (void *)1 )
    {
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "messageIdFromMessage:", v8));
      if ( objc_msgSend(v11, "length") )
      {
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "actionFromMessage:", v8));
        v13 = objc_msgSend(v12, "length");
        objc_release(v12);
        objc_release(v11);
        if ( v13 )
        {
          v7 = objc_retain(v8);
LABEL_11:
          objc_release(v9);
          objc_release(v8);
          goto LABEL_12;
        }
      }
      else
      {
        objc_release(v11);
      }
    }
    v7 = 0;
    goto LABEL_11;
  }
  v7 = 0;
LABEL_13:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v7);
}