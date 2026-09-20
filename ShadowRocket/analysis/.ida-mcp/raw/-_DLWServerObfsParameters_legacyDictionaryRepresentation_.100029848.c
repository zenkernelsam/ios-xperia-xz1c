// -[DLWServerObfsParameters legacyDictionaryRepresentation] @ 0x100029848
id __cdecl -[DLWServerObfsParameters legacyDictionaryRepresentation](DLWServerObfsParameters *self, SEL a2)
{
  void *v3; // x19
  unsigned int v4; // w0
  NSDictionary *options; // x2

  v3 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
  if ( -[NSString length](self->_host, "length") )
    objc_msgSend(v3, "setObject:forKeyedSubscript:", self->_host, CFSTR("Host"));
  if ( -[NSDictionary count](self->_headers, "count") )
    objc_msgSend(v3, "addEntriesFromDictionary:", self->_headers);
  if ( -[NSDictionary count](self->_options, "count") )
  {
    v4 = -[NSString isEqualToString:](self->_obfs, "isEqualToString:", CFSTR("xhttp"));
    options = self->_options;
    if ( v4 )
      objc_msgSend(v3, "setObject:forKeyedSubscript:", options, &stru_100735290);
    else
      objc_msgSend(v3, "addEntriesFromDictionary:", options);
  }
  return objc_autoreleaseReturnValue(v3);
}
