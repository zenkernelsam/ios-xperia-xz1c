// -[DLWServerIndexManager uuidForTitle:] @ 0x10006ab50
id __cdecl -[DLWServerIndexManager uuidForTitle:](DLWServerIndexManager *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x20
  void *v6; // x0
  void *v7; // x22
  void *v8; // x21

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uppercaseString"));
    v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKey:](self->_ndic, "objectForKey:", v5));
    v7 = v6;
    if ( v6 )
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "uuid"));
    else
      v8 = 0;
    objc_release(v7);
    objc_release(v5);
  }
  else
  {
    v8 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}
