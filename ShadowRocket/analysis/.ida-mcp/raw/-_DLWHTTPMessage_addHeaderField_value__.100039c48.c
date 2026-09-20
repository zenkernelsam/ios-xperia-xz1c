// -[DLWHTTPMessage addHeaderField:value:] @ 0x100039c48
void __cdecl -[DLWHTTPMessage addHeaderField:value:](DLWHTTPMessage *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x0
  void *v8; // x20
  void *v9; // x21
  DLWHTTPHeaderField *v10; // x0
  DLWHTTPHeaderField *v11; // x23

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = v7;
  if ( v6 && v7 )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "lowercaseString"));
    v10 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](self->_headerFields, "objectForKeyedSubscript:", v9));
    if ( v10 )
    {
      v11 = v10;
      -[DLWHTTPHeaderField addValue:](v10, "addValue:", v8);
    }
    else
    {
      v11 = -[DLWHTTPHeaderField initWithName:value:](
              objc_alloc(&OBJC_CLASS___DLWHTTPHeaderField),
              "initWithName:value:",
              v6,
              v8);
      -[NSMutableDictionary setObject:forKeyedSubscript:](self->_headerFields, "setObject:forKeyedSubscript:", v11, v9);
    }
    objc_release(v11);
    objc_release(v9);
  }
  objc_release(v8);
  objc_release(v6);
}
