// -[FMDatabase openWithFlags:vfs:] @ 0x100238748
bool __cdecl -[FMDatabase openWithFlags:vfs:](FMDatabase *self, SEL a2, int a3, id a4)
{
  id v6; // x19
  bool v7; // w21
  __int64 v8; // x0

  v6 = objc_retain(a4);
  if ( self->_isOpen )
  {
    v7 = 1;
  }
  else
  {
    if ( self->_db )
      -[FMDatabase close](self, "close");
    v8 = sqlite3_open_v2(
           -[FMDatabase sqlitePath](self, "sqlitePath"),
           (sqlite3 **)&self->_db,
           a3,
           (const char *)objc_msgSend(objc_retainAutorelease(v6), "UTF8String"));
    if ( (_DWORD)v8 )
    {
      NSLog(&CFSTR("error opening!: %d").isa, v8);
      v7 = 0;
    }
    else
    {
      if ( self->_maxBusyRetryTimeInterval > 0.0 )
        -[FMDatabase setMaxBusyRetryTimeInterval:](self, "setMaxBusyRetryTimeInterval:");
      v7 = 1;
      self->_isOpen = 1;
    }
  }
  objc_release(v6);
  return v7;
}
