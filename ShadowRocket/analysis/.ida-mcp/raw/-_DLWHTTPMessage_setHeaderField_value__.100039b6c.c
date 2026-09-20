// -[DLWHTTPMessage setHeaderField:value:] @ 0x100039b6c
void __cdecl -[DLWHTTPMessage setHeaderField:value:](DLWHTTPMessage *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  void *v8; // x21
  NSMutableDictionary *headerFields; // x0
  DLWHTTPHeaderField *v10; // x0
  DLWHTTPHeaderField *v11; // x23

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( v6 )
  {
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "lowercaseString"));
    headerFields = self->_headerFields;
    if ( v7 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](headerFields, "objectForKeyedSubscript:", v8));
      if ( v10 )
      {
        v11 = v10;
        -[DLWHTTPHeaderField setValue:](v10, "setValue:", v7);
      }
      else
      {
        v11 = -[DLWHTTPHeaderField initWithName:value:](
                objc_alloc(&OBJC_CLASS___DLWHTTPHeaderField),
                "initWithName:value:",
                v6,
                v7);
        -[NSMutableDictionary setObject:forKeyedSubscript:](
          self->_headerFields,
          "setObject:forKeyedSubscript:",
          v11,
          v8);
      }
      objc_release(v11);
    }
    else
    {
      -[NSMutableDictionary removeObjectForKey:](headerFields, "removeObjectForKey:", v8);
    }
    objc_release(v8);
  }
  objc_release(v7);
  objc_release(v6);
}
