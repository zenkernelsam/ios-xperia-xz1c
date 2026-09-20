// -[DLWHTTPMessage hasHeaderField:] @ 0x100039d1c
bool __cdecl -[DLWHTTPMessage hasHeaderField:](DLWHTTPMessage *self, SEL a2, id a3)
{
  void *v4; // x20
  id v5; // x0
  bool v6; // w19

  if ( !a3 )
    return 0;
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "lowercaseString"));
  v5 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](self->_headerFields, "objectForKeyedSubscript:", v4));
  v6 = v5 != 0;
  objc_release(v5);
  objc_release(v4);
  return v6;
}
