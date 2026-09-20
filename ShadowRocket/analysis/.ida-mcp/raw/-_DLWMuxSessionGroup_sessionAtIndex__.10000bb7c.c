// -[DLWMuxSessionGroup sessionAtIndex:] @ 0x10000bb7c size=0x74
id __cdecl -[DLWMuxSessionGroup sessionAtIndex:](DLWMuxSessionGroup *self, SEL a2, unsigned __int64 a3)
{
  DLWMuxSession *v3; // x19
  GCDLinkedMap *map; // x19
  NSNumber *v5; // x20

  if ( self->_isSingleMode )
  {
    v3 = objc_retain(self->_session);
  }
  else
  {
    map = self->_map;
    v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInteger:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInteger:", a3));
    v3 = (DLWMuxSession *)objc_retainAutoreleasedReturnValue(-[GCDLinkedMap objectForKeyedSubscript:](map, "objectForKeyedSubscript:", v5));
    objc_release(v5);
  }
  return objc_autoreleaseReturnValue(v3);
}