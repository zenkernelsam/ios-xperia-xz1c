// -[DLWXHTTPSocket urlEncodedString:] @ 0x100032fd4
id __cdecl -[DLWXHTTPSocket urlEncodedString:](DLWXHTTPSocket *self, SEL a2, id a3)
{
  __int64 v3; // x20
  id v4; // x19
  void *v5; // x0
  void *v6; // x20
  void *v7; // x21
  id v8; // x0

  v3 = qword_1008013F0;
  v4 = objc_retain(a3);
  if ( v3 != -1 )
    sub_100520F00();
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "stringByAddingPercentEncodingWithAllowedCharacters:", qword_1008013E8));
  v6 = v5;
  if ( v5 )
    v7 = v5;
  else
    v7 = v4;
  v8 = objc_retainAutoreleaseReturnValue(v7);
  objc_release(v4);
  objc_release(v6);
  return v7;
}
