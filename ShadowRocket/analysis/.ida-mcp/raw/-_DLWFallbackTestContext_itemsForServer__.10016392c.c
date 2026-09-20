// -[DLWFallbackTestContext itemsForServer:] @ 0x10016392c
id __cdecl -[DLWFallbackTestContext itemsForServer:](DLWFallbackTestContext *self, SEL a2, id a3)
{
  NSMutableDictionary *itemsByServerId; // x19
  void *v4; // x20
  void *v5; // x0
  void *v6; // x19
  void *v7; // x21
  id v8; // x0

  itemsByServerId = self->_itemsByServerId;
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "uuid"));
  v5 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](itemsByServerId, "objectForKeyedSubscript:", v4));
  v6 = v5;
  if ( v5 )
    v7 = v5;
  else
    v7 = (void *)__NSArray0__;
  v8 = objc_retainAutoreleaseReturnValue(v7);
  objc_release(v6);
  objc_release(v4);
  return v7;
}
