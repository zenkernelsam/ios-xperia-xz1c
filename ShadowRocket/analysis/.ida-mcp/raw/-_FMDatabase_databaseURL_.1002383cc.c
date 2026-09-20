// -[FMDatabase databaseURL] @ 0x1002383cc
NSURL *__cdecl -[FMDatabase databaseURL](FMDatabase *self, SEL a2)
{
  if ( self->_databasePath )
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSURL fileURLWithPath:](&OBJC_CLASS___NSURL, "fileURLWithPath:")));
  else
    return (NSURL *)objc_autoreleaseReturnValue(0);
}
