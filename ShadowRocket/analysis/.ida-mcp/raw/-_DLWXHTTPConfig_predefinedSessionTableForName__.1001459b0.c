// -[DLWXHTTPConfig predefinedSessionTableForName:] @ 0x1001459b0 size=0x64
id __cdecl -[DLWXHTTPConfig predefinedSessionTableForName:](DLWXHTTPConfig *self, SEL a2, id a3)
{
  __int64 v3; // x20
  id v4; // x19
  void *v5; // x20

  v3 = qword_100801708;
  v4 = objc_retain(a3);
  if ( v3 != -1 )
    sub_1005219FC();
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)qword_100801700, "objectForKeyedSubscript:", v4));
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}