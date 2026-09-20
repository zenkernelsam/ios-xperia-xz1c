// -[DLWServerIndexManager _removeServerNameIndexWithKey:uuid:] @ 0x10006b6e4
void __cdecl -[DLWServerIndexManager _removeServerNameIndexWithKey:uuid:](
        DLWServerIndexManager *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  id v7; // x20
  void *v8; // x0
  void *v9; // x22
  void *v10; // x23
  unsigned int v11; // w24

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKey:](self->_ndic, "objectForKey:", v6));
  v9 = v8;
  if ( v8 )
  {
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "uuid"));
    v11 = (unsigned int)objc_msgSend(v10, "isEqualToString:", v7);
    objc_release(v10);
    if ( v11 )
      -[NSMutableDictionary removeObjectForKey:](self->_ndic, "removeObjectForKey:", v6);
  }
  objc_release(v9);
  objc_release(v7);
  objc_release(v6);
}
