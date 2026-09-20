// -[DLWServerIndexManager titleForUUID:] @ 0x10006ac54
id __cdecl -[DLWServerIndexManager titleForUUID:](DLWServerIndexManager *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x0
  void *v6; // x21
  void *v7; // x20

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](self->_rdic, "objectForKeyedSubscript:", v4));
    v6 = v5;
    if ( v5 )
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "title"));
    else
      v7 = 0;
    objc_release(v6);
  }
  else
  {
    v7 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v7);
}
