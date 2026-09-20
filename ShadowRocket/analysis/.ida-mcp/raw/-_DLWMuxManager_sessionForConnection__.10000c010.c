// -[DLWMuxManager sessionForConnection:] @ 0x10000c010 size=0xc0
id __cdecl -[DLWMuxManager sessionForConnection:](DLWMuxManager *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableDictionary *v5; // x21
  void *v6; // x22
  void *v7; // x20
  void *v8; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxManager groups](self, "groups"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "sessionId"));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v6));
  objc_release(v6);
  objc_release(v5);
  if ( v7 )
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "sessionAtIndex:", (unsigned int)objc_msgSend(
                                                                                                v4,
                                                                                                "groupId")));
  else
    v8 = 0;
  objc_release(v7);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}