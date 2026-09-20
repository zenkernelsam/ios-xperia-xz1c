// -[DLWHTTPMessage valueForHeaderField:] @ 0x100039d84
id __cdecl -[DLWHTTPMessage valueForHeaderField:](DLWHTTPMessage *self, SEL a2, id a3)
{
  void *v4; // x19
  void *v5; // x0
  void *v6; // x21
  void *v7; // x20

  if ( a3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "lowercaseString"));
    v5 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](self->_headerFields, "objectForKeyedSubscript:", v4));
    v6 = v5;
    if ( v5 )
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "value"));
    else
      v7 = 0;
    objc_release(v6);
    objc_release(v4);
  }
  else
  {
    v7 = 0;
  }
  return objc_autoreleaseReturnValue(v7);
}
