// -[DLWURLProtocol addHeaderField:value:] @ 0x1000c9000
void __cdecl -[DLWURLProtocol addHeaderField:value:](DLWURLProtocol *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x0
  void *v8; // x20
  void *v9; // x22
  int status_code; // w8
  void *v11; // x23

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = v7;
  if ( v6 && v7 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](self->_headerFields, "objectForKeyedSubscript:", v6));
    status_code = self->_parser.status_code;
    if ( status_code == 304
      || (unsigned int)(status_code - 300) > 0x63
      || objc_msgSend(v6, "caseInsensitiveCompare:", CFSTR("location")) )
    {
      if ( v9 )
      {
LABEL_7:
        v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "stringByAppendingFormat:", CFSTR(", %@"), v8));
        -[NSMutableDictionary setObject:forKeyedSubscript:](
          self->_headerFields,
          "setObject:forKeyedSubscript:",
          v11,
          v6);
        objc_release(v11);
LABEL_10:
        objc_release(v9);
        goto LABEL_11;
      }
    }
    else
    {
      objc_storeStrong((id *)&self->_location, a4);
      if ( v9 )
        goto LABEL_7;
    }
    -[NSMutableDictionary setObject:forKeyedSubscript:](self->_headerFields, "setObject:forKeyedSubscript:", v8, v6);
    goto LABEL_10;
  }
LABEL_11:
  objc_release(v8);
  objc_release(v6);
}
