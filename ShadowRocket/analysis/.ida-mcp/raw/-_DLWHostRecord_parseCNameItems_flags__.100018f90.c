// -[DLWHostRecord parseCNameItems:flags:] @ 0x100018f90
bool __cdecl -[DLWHostRecord parseCNameItems:flags:](DLWHostRecord *self, SEL a2, id a3, unsigned __int8 a4)
{
  int v4; // w20
  id v6; // x19
  void *v7; // x22
  unsigned int v8; // w23
  void *v9; // x22
  void *v10; // x23
  void *v11; // x25
  void *v12; // x24
  bool v13; // w25
  void *v14; // x0
  NSOrderedSet *v15; // x26
  NSArray *v16; // x0
  NSArray *servers; // x8

  v4 = a4;
  v6 = objc_retain(a3);
  if ( (unsigned __int64)objc_msgSend(v6, "count") >= 2
    && (v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectAtIndexedSubscript:", 1)),
        v8 = (unsigned int)objc_msgSend(v7, "hasPrefix:", CFSTR("server:")),
        objc_release(v7),
        v8) )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "firstObject"));
    v10 = objc_msgSend(v6, "mutableCopy");
    objc_msgSend(v10, "removeObjectAtIndex:", 0);
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectAtIndexedSubscript:", 0));
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "substringFromIndex:", 7));
    objc_release(v11);
    if ( objc_msgSend(v12, "length") )
      objc_msgSend(v10, "setObject:atIndexedSubscript:", v12, 0);
    else
      objc_msgSend(v10, "removeObjectAtIndex:", 0);
    v14 = objc_msgSend(v10, "count");
    v13 = v14 != 0;
    if ( v14 )
    {
      objc_storeStrong((id *)&self->_ptr, v9);
      v15 = objc_retainAutoreleasedReturnValue(+[NSOrderedSet orderedSetWithArray:](&OBJC_CLASS___NSOrderedSet, "orderedSetWithArray:", v10));
      v16 = objc_retainAutoreleasedReturnValue(-[NSOrderedSet array](v15, "array"));
      servers = self->_servers;
      self->_servers = v16;
      objc_release(servers);
      objc_release(v15);
      -[DLWHostRecord setType:](self, "setType:", v4 | 1u);
    }
    objc_release(v12);
    objc_release(v10);
    objc_release(v9);
  }
  else
  {
    v13 = 0;
  }
  objc_release(v6);
  return v13;
}
