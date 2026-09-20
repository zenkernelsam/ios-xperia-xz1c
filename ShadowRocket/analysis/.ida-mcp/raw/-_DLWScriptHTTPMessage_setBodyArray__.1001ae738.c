// -[DLWScriptHTTPMessage setBodyArray:] @ 0x1001ae738
void __cdecl -[DLWScriptHTTPMessage setBodyArray:](DLWScriptHTTPMessage *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableData *v5; // x21
  _BYTE *v6; // x22
  unsigned __int64 v7; // x23
  void *v8; // x24

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", objc_msgSend(v4, "count")));
  v6 = -[NSMutableData mutableBytes](objc_retainAutorelease(v5), "mutableBytes");
  if ( objc_msgSend(v4, "count") )
  {
    v7 = 0;
    do
    {
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectAtIndexedSubscript:", v7));
      v6[v7] = (unsigned __int8)objc_msgSend(v8, "unsignedIntValue");
      objc_release(v8);
      ++v7;
    }
    while ( v7 < (unsigned __int64)objc_msgSend(v4, "count") );
  }
  -[DLWScriptHTTPMessage setData:](self, "setData:", v5);
  objc_release(v5);
  objc_release(v4);
}
