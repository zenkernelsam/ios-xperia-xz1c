// -[DLWHijackDnsSet containsAddress:port:] @ 0x10008653c
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWHijackDnsSet containsAddress:port:](
        DLWHijackDnsSet *self,
        SEL a2,
        unsigned int a3,
        unsigned __int16 a4)
{
  int v4; // w19
  __int64 v5; // x20
  bool v7; // w19
  NSMutableDictionary *map; // x21
  NSNumber *v9; // x22
  void *v10; // x20
  unsigned __int16 v11; // w0

  v4 = a4;
  v5 = *(_QWORD *)&a3;
  if ( ((unsigned int)-[NSMutableIndexSet containsIndex:](self->_set, "containsIndex:", a4) & 1) != 0 )
    return 1;
  map = self->_map;
  v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v5));
  v10 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](map, "objectForKeyedSubscript:", v9));
  objc_release(v9);
  if ( v10 )
  {
    v11 = (unsigned __int16)objc_msgSend(v10, "intValue");
    if ( v11 )
      v7 = v11 == v4;
    else
      v7 = 1;
  }
  else
  {
    v7 = 0;
  }
  objc_release(v10);
  return v7;
}
