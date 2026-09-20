// -[DLWServerIndexManager addServer:] @ 0x10006b1cc
void __cdecl -[DLWServerIndexManager addServer:](DLWServerIndexManager *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  unsigned __int8 v6; // w22
  NSMutableDictionary *sdic; // x21
  void *v8; // x22
  NSMutableDictionary *rdic; // x20
  void *v10; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "title"));
  if ( objc_msgSend(v5, "length") )
  {
    objc_release(v5);
  }
  else
  {
    v6 = (unsigned __int8)objc_msgSend(v4, "isSubscribe");
    objc_release(v5);
    if ( (v6 & 1) == 0 )
    {
      sdic = self->_sdic;
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
      -[NSMutableDictionary removeObjectForKey:](sdic, "removeObjectForKey:", v8);
      objc_release(v8);
      rdic = self->_rdic;
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uuid"));
      -[NSMutableDictionary removeObjectForKey:](rdic, "removeObjectForKey:", v10);
      objc_release(v10);
      goto LABEL_5;
    }
  }
  -[DLWServerIndexManager _uniqueKeyServer:](self, "_uniqueKeyServer:", v4);
LABEL_5:
  objc_release(v4);
}
