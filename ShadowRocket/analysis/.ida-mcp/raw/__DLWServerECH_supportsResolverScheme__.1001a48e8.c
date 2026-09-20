// +[DLWServerECH supportsResolverScheme:] @ 0x1001a48e8
bool __cdecl +[DLWServerECH supportsResolverScheme:](id a1, SEL a2, id a3)
{
  id v3; // x19
  void *v4; // x20
  void *v5; // x21
  unsigned __int8 v6; // w20

  v3 = objc_retain(a3);
  if ( objc_msgSend(v3, "length") )
  {
    if ( qword_1008017E0 != -1 )
      sub_100521AAC();
    v4 = (void *)qword_1008017D8;
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "lowercaseString"));
    v6 = (unsigned __int8)objc_msgSend(v4, "containsObject:", v5);
    objc_release(v5);
  }
  else
  {
    v6 = 0;
  }
  objc_release(v3);
  return v6;
}
