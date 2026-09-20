// +[DLWTunnelControlMessage messageIdFromMessage:] @ 0x1001dc83c size=0x68
id __cdecl +[DLWTunnelControlMessage messageIdFromMessage:](id a1, SEL a2, id a3)
{
  void *v3; // x19
  __int64 v4; // x0
  void *v5; // x20
  id v6; // x0

  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "objectForKeyedSubscript:", CFSTR("id")));
  v4 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(v3, v4) & 1) != 0 )
    v5 = v3;
  else
    v5 = 0;
  v6 = objc_retainAutoreleaseReturnValue(v5);
  objc_release(v3);
  return v5;
}