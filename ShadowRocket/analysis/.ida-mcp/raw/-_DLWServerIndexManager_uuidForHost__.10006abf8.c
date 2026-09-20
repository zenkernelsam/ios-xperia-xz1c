// -[DLWServerIndexManager uuidForHost:] @ 0x10006abf8
id __cdecl -[DLWServerIndexManager uuidForHost:](DLWServerIndexManager *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x20

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
    v5 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKey:](self->_sdic, "objectForKey:", v4));
  else
    v5 = 0;
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
