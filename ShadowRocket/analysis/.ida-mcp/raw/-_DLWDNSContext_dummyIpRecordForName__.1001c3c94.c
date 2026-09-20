// -[DLWDNSContext dummyIpRecordForName:] @ 0x1001c3c94
id __cdecl -[DLWDNSContext dummyIpRecordForName:](DLWDNSContext *self, SEL a2, id a3)
{
  id v4; // x20
  __CFDictionary **p_dummyMap; // x21
  NSString *v6; // x22
  unsigned int current_ip; // w8
  unsigned int v9; // [xsp+4h] [xbp-3Ch] BYREF
  char v10[16]; // [xsp+8h] [xbp-38h] BYREF

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  p_dummyMap = &self->_dummyMap;
  v6 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->_dummyMap, v4));
  if ( !v6 )
  {
    current_ip = self->_incrementer.current_ip;
    if ( current_ip > self->_incrementer.range_end )
    {
      current_ip = self->_incrementer.range_start;
      self->_incrementer.wrapped = 1;
    }
    self->_incrementer.current_ip = current_ip + 1;
    v9 = bswap32(current_ip);
    inet_ntop(2, &v9, v10, 0x10u);
    v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithCString:encoding:](&OBJC_CLASS___NSString, "stringWithCString:encoding:", v10, 4));
    if ( self->_incrementer.wrapped )
      sub_100521C50(&self->_dummyMap, v6, v4);
    CFDictionarySetValue(*p_dummyMap, v4, v6);
    CFDictionarySetValue(*p_dummyMap, v6, v4);
  }
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
