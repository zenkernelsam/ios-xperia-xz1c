// +[DLWTunnelControlMessage isSuccessMessage:] @ 0x1001dc974 size=0x58
bool __cdecl +[DLWTunnelControlMessage isSuccessMessage:](id a1, SEL a2, id a3)
{
  void *v3; // x0
  void *v4; // x19
  unsigned __int8 v5; // w20

  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "objectForKeyedSubscript:", CFSTR("ok")));
  v4 = v3;
  if ( v3 )
    v5 = (unsigned __int8)objc_msgSend(v3, "boolValue");
  else
    v5 = 1;
  objc_release(v4);
  return v5;
}